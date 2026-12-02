#include "../src/net/fd.h"          // Fd
#include "../src/net/server.h"      // Server
#include "../src/net/thread_pool.h" // Thread_pool
#include "../src/store/store.h"     // Store

#include <gtest/gtest.h> // TEST, EXPECT_EQ

#include <arpa/inet.h>  // inet_pton, htons
#include <netinet/in.h> // sockaddr_in
#include <sys/socket.h> // socket, connect, send, recv, sockaddr, AF_INET, SOCK_STREAM

#include <cstdint> // std::uint16_t
#include <string>
#include <thread> // std::thread
#include <vector>


namespace
{
    constexpr std::uint16_t PORT{23000};

    // Connects to the server on this machine (127.0.0.1).
    Fd connect_to_server()
    {
        Fd fd{socket(AF_INET, SOCK_STREAM, 0)};
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(PORT);
        inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
        connect(fd.get(), reinterpret_cast<sockaddr *>(&address), sizeof(address));
        return fd;
    }

    // Sends one line, then reads one byte at a time until '\n'. Slow, but it can never read past the reply.
    std::string request(const Fd &fd, const std::string &line)
    {
        std::string message = line + '\n';
        send(fd.get(), message.data(), message.size(), 0);

        std::string reply{};
        char c{};
        while (recv(fd.get(), &c, 1, 0) == 1 && c != '\n')
            reply.push_back(c);
        return reply;
    }
}

TEST(ServerE2E, ManyClientsIncrOneKey)
{
    constexpr int client_count{4};
    constexpr int incrs_per_client{100};

    // Leaked on purpose: run() loops forever, so this thread can't be joined and these must outlive it.
    Store *store = new Store{};
    Thread_pool *pool = new Thread_pool{client_count};
    Server *server = new Server{PORT, *pool, *store};
    std::thread{[server]
                { server->run(); }}
        .detach();

    std::vector<std::thread> clients{};
    for (int c{0}; c < client_count; ++c)
    {
        clients.emplace_back([]
                             {
            Fd fd = connect_to_server();
            for (int i{0}; i < incrs_per_client; ++i)
                request(fd, "INCR $counter"); });
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server();
    EXPECT_EQ(request(checker, "GET $counter"), ":" + std::to_string(client_count * incrs_per_client));
}
