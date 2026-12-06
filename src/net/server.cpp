#include "server.h"
#include "../store/store.h" // Store
#include "../types/error.h" // Error, Error_code
#include "../types/fd.h"    // Fd
#include "handle_client.h"  // Handle_client::handle_client
#include "thread_pool.h"    // Thread_pool

#include <arpa/inet.h>  // htons, htonl, ntohs
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, getsockname, listen, accept, shutdown, sockaddr, socklen_t, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_REUSEADDR, SOMAXCONN, SHUT_RDWR

#include <cerrno>             // errno
#include <condition_variable> // std::condition_variable::wait, notify_all
#include <cstdint>            // std::uint16_t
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
Server::Server(std::uint16_t port, Thread_pool &pool, Store &store)
    : m_pool(pool), m_store(store)
{
    initialise_listener(port);
}

void Server::run()
{
    try
    {
        accept_clients();
    }
    catch (...)
    {
        // e.g. std::bad_alloc. Jobs already running still use this Server, so disconnect them and wait for them
        // before the exception can reach code that destroys the Server (like main's catch).
        stop();
        wait_for_clients();
        throw;
    }
    wait_for_clients();
}

void Server::stop()
{
    // The lock is held across the shutdown() calls on purpose: while it is held no job can remove (and then
    // close) a descriptor, so every number in m_client_fds is still that client's socket. shutdown() doesn't block.
    std::lock_guard lock{m_clients_mutex};
    m_stopping = true; // set under the lock, so run() can't add a client after the loop below

    // shutdown(fd, SHUT_RDWR) ends a connection in both directions (no more reads or writes) but, unlike
    // close(), leaves the descriptor open: its owner (m_listen_fd, or the client job's Fd) still closes it.
    // Return values are ignored: the only expected failure is a client that has already disconnected.

    // On Linux, shutting down a listening socket wakes the thread blocked in accept(), which returns -1.
    shutdown(m_listen_fd.get(), SHUT_RDWR);

    // A worker blocked in recv() on one of these gets 0, exactly as if the client had disconnected, so
    // handle_client returns. recv() still hands over bytes that already arrived first, so a client in the pool's
    // queue still has the commands it sent before stop() run (their replies then fail to send).
    for (const int fd : m_client_fds)
    {
        shutdown(fd, SHUT_RDWR);
    }
}

// Private
void Server::initialise_listener(std::uint16_t port)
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

    // Reads back the address the socket was bound to. Only matters for port 0, where the OS picked the port.
    sockaddr_in bound_address{};
    socklen_t bound_address_size{sizeof(bound_address)};
    if (getsockname(m_listen_fd.get(), reinterpret_cast<sockaddr *>(&bound_address), &bound_address_size) == -1)
    {
        throw_error(Error_code::server_getsockname_failed);
    }
    m_port = ntohs(bound_address.sin_port); // network-to-host-short: the reverse of htons
    // listen opens up the socket to clients - if a client connects before accept(listen_fd) then it is added to a queue
    // the oldest client is then taken when accept() is called/accept blocks until a new client joins
    // SOMAXCONN - allows the waiting queue to contain the max amount of clients in the backlog.
    if (listen(m_listen_fd.get(), SOMAXCONN) == -1)
    {
        throw_error(Error_code::server_listen_failed);
    }
}

void Server::accept_clients()
{
    while (true)
    {
        // accept() blocks until a client connects, or until stop() shuts the listening socket down.
        // The two nullptrs: we don't need the client's address, so accept() doesn't write it anywhere.
        Fd client{accept(m_listen_fd.get(), nullptr, nullptr)};

        { // lock scope
            std::lock_guard lock{m_clients_mutex};
            if (m_stopping)
            {
                return; // stop() was called. If accept() still returned a client, ~Fd closes it here.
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

        // From here the Client_connection owns both the socket and its m_client_fds entry. Its constructor is
        // noexcept, so nothing can throw between the insert above and this.
        m_pool.submit(
            [this, connection = Client_connection{*this, std::move(client)}]() -> void
            { Handle_client::handle_client(connection.fd(), m_store); });
    }
}

void Server::wait_for_clients()
{
    // Every Client_connection calls remove_client when destroyed. Once the set is empty no job touches the Server.
    std::unique_lock lock{m_clients_mutex};
    m_clients_cv.wait(lock, [this]
                      { return m_client_fds.empty(); });
}

void Server::remove_client(int fd)
{
    std::lock_guard lock{m_clients_mutex};
    m_client_fds.erase(fd);

    // Notified while the lock is still held: once run() sees the set empty it returns and the Server may be
    // destroyed, so this must not touch m_clients_cv after unlocking.
    if (m_client_fds.empty())
    {
        m_clients_cv.notify_all();
    }
}
