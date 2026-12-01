#include "server.h"
#include "../store/store.h" // Store
#include "../types/error.h" // Error, Error_code
#include "fd.h"             // Fd
#include "handle_client.h"  // Handle_client::handle_client
#include "thread_pool.h"    // Thread_pool

#include <arpa/inet.h>  // htons, htonl
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept, SOMAXCONN

#include <cerrno>       // errno
#include <cstdint>      // uint16_t
#include <cstdio>       // perror
#include <system_error> // std::generic_category
#include <utility>      // std::move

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
        // TODO: both comments below are off. accept() blocks (the thread sleeps), it doesn't spin.
        //       The two nullptrs don't filter who can connect: check `man 2 accept` for what they are.
        // spins until accepted
        // TODO: Fd client{accept(...)} and !client.is_valid() match how initialise_listener does it
        Fd client = Fd(accept(m_listen_fd.get(), nullptr, nullptr)); // nullptr, nullptr. accept anyone

        if (client.get() == -1)
        {
            perror("accept");
            continue;
        }
        Handle_client::handle_client(std::move(client), m_store);
    }
}

// Private
[[noreturn]] void Server::throw_error(Error_code code)
{
    // no close needed: if the constructor throws, the already-built m_listen_fd member is destroyed, which closes it
    // errno is read first, before anything else can overwrite it. Its text (e.g. "Address already in use") becomes the detail.
    int err = errno;
    throw Error{code, std::generic_category().message(err)};
}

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
    // htonl = host to network long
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
