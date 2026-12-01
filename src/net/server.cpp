#include "server.h"
#include "../store/store.h" // Store
#include "thread_pool.h"    // Thread_pool

#include <arpa/inet.h>  // htons, htonl
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, listen, recv, send, MSG_NOSIGNAL
#include <sys/types.h>  // ssize_t
#include <unistd.h>     // close

#include <array>
#include <cerrno>   // errno
#include <cstddef>  // std::size_t
#include <cstdint>  // uint16_t
#include <cstdio>   // perror
#include <iostream> // std::cout (debugging)
#include <string>
#include <string_view>
#include <system_error> // std::system_error, std::generic_category

Server::Server(uint16_t port, Thread_pool &pool, Store &store)
    : m_pool(pool), m_store(store)
{
    initialise_listener(port);
}

Server::~Server()
{
    if (m_listen_fd != -1)
    {
        close(m_listen_fd);
    }
}

[[noreturn]] void Server::throw_error(const std::string &s)
{
    int err = errno;
    if (m_listen_fd != -1)
    {
        close(m_listen_fd);
    }
    throw std::system_error(err, std::generic_category(), s);
}


void Server::initialise_listener(uint16_t port)
{
    if (m_listen_fd != -1)
    {
        close(m_listen_fd);
    }

    // AF_INET = IPv4, SOCK_STREAM = TCP
    m_listen_fd = socket(AF_INET, SOCK_STREAM, 0); // creates socket, returns FD, -1 if fails
    if (m_listen_fd == -1)
    {
        throw_error("socket");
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
    if (setsockopt(m_listen_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) == -1)
    {
        throw_error("set socket option");
    }

    // connects the address to the socket
    if (bind(m_listen_fd, reinterpret_cast<sockaddr *>(&server_address), sizeof(server_address)) == -1)
    {
        throw_error("bind");
    }
    // listen opens up the socket to clients - if a client connects before accept(listen_fd) then it is added to a queue
    // the oldest client is then taken when accept() is called/accept blocks until a new client joins
    // SOMAXCONN - allows the waiting queue to contain the max amount of clients in the backlog.
    if (listen(m_listen_fd, SOMAXCONN) == -1)
    {
        throw_error("listen");
    }
}
