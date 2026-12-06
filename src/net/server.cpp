#include "server.h"
#include "../store/store.h" // Store
#include "../types/error.h" // Error, Error_code
#include "../types/fd.h"    // Fd
#include "handle_client.h"  // Handle_client::handle_client
#include "thread_pool.h"    // Thread_pool

#include <arpa/inet.h>  // htons, htonl
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept, shutdown, sockaddr, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_REUSEADDR, SOMAXCONN, SHUT_RDWR

#include <cerrno>             // errno
#include <condition_variable> // std::condition_variable::wait, notify_all
#include <cstdint>            // uint16_t
#include <cstdio>             // std::perror
#include <mutex>              // std::lock_guard, std::unique_lock
#include <system_error>       // std::generic_category
#include <unordered_set>
#include <utility> // std::move

namespace
{
    // throws Error with code, using errno's text as the detail
    [[noreturn]] void throw_error(Error_code code)
    {
        // no close needed: if the constructor throws, the already-built m_listen_fd member is destroyed, which closes it
        // errno is read first, before anything else can overwrite it. Its text (e.g. "Address already in use") becomes the detail.
        int err = errno;
        throw Error{code, std::generic_category().message(err)};
    }

}

// Public
Server::Server(uint16_t port, Thread_pool &pool, Store &store)
    : m_pool(pool), m_store(store)
{
    initialise_listener(port);
}

void Server::run()
{
    while (true)
    {
        // accept() blocks until a client connects, or until stop() shuts the listening socket down.
        Fd client{accept(m_listen_fd.get(), nullptr, nullptr)}; // nullptr, nullptr. accept anyone

        { // lock scope
            std::lock_guard lock{m_clients_mutex};

            if (m_stop)
            {
                break; // a client accepted at the same moment is closed by ~Fd as the loop exits
            }

            // Added before submit, so stop() also disconnects clients still waiting in the pool's queue
            if (client.is_valid())
            {
                m_client_fds.insert(client.get());
            }
        }

        if (!client.is_valid())
        {
            std::perror("accept");
            continue;
        }

        m_pool.submit(
            [this, fd = std::move(client)]() mutable -> void
            {
                Handle_client::handle_client(fd, m_store);
                remove_client(fd.get()); 
                fd.reset();              });
    }

    // Every client job uses this Server (m_store, remove_client), so wait until all of them, queued ones included,
    // have finished. After this no job touches the Server, so the caller may destroy it once run() returns.
    std::unique_lock lock{m_clients_mutex};
    m_clients_cv.wait(lock, [this]
                      { return m_client_fds.empty(); });
}

void Server::stop() noexcept
{
    std::lock_guard lock{m_clients_mutex};
    m_stop = true; 

    // Wakes it from the sleep induced by accept()
    shutdown(m_listen_fd.get(), SHUT_RDWR);

    for (const int fd : m_client_fds)
    {
        shutdown(fd, SHUT_RDWR);
    }
}

// Private
void Server::initialise_listener(uint16_t port)
{
    // AF_INET = IPv4, SOCK_STREAM = TCP
    // socket() returns a new FD, or -1 if it fails. reset() closes any old listener first.
    m_listen_fd.reset(socket(AF_INET, SOCK_STREAM, 0));
    if (!m_listen_fd.is_valid())
    {
        throw_error(Error_code::server_socket_failed);
    }

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET; // IPv4
    // htons = host-to-network-short
    // htonl = host-to-network-long
    // both just ensure endianness is correct (e.g. converts to big-endian)
    server_address.sin_port = htons(port);
    server_address.sin_addr.s_addr = htonl(INADDR_ANY); // accept connections from any interface (Wi-Fi, localhost, Ethernet etc.)

    constexpr int one{1};
    // sets socket options
    //  SOL_SOCKET = socket level
    //  SO_REUSEADDR = general settings. Time wait fix
    if (setsockopt(m_listen_fd.get(), SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) == -1)
    {
        throw_error(Error_code::server_setsockopt_failed);
    }

    // connects the address to the socket
    if (bind(m_listen_fd.get(), reinterpret_cast<sockaddr *>(&server_address), sizeof(server_address)) == -1)
    {
        throw_error(Error_code::server_bind_failed);
    }
    // listen opens up the socket to clients - if a client connects before accept(listen_fd) then it is added to a queue
    // the oldest client is then taken when accept() is called/accept blocks until a new client joins
    // SOMAXCONN - allows the waiting queue to contain the max amount of clients in the backlog.
    if (listen(m_listen_fd.get(), SOMAXCONN) == -1)
    {
        throw_error(Error_code::server_listen_failed);
    }
}

void Server::remove_client(int fd)
{
    std::lock_guard lock{m_clients_mutex};
    m_client_fds.erase(fd);

    if (m_client_fds.empty())
    {
        m_clients_cv.notify_all();
    }
}
