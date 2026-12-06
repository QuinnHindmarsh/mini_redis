#include "../src/core/config.h"     // Config::AOF_PATH
#include "../src/net/server.h"      // Server
#include "../src/net/thread_pool.h" // Thread_pool
#include "../src/store/store.h"     // Store
#include "../src/types/fd.h"        // Fd

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_TRUE

#include <arpa/inet.h>  // inet_pton, htons
#include <netinet/in.h> // sockaddr_in
#include <sys/socket.h> // socket, connect, send, recv, sockaddr, AF_INET, SOCK_STREAM
#include <sys/types.h>  // ssize_t

#include <cstddef> // std::size_t
#include <cstdint>    // std::uint16_t
#include <filesystem> // std::filesystem::path, std::filesystem::create_directories, std::filesystem::remove
#include <string>     // std::string, std::to_string, std::string::starts_with
#include <string_view>
#include <thread> // std::thread
#include <vector>


// Every test shares one server, so each test uses its own keys.
// The server logs to logs/e2e_tests.aof, not the real log, and that file is emptied at the start of each run.

// SOMEDAY: these tests never read the AOF, and the server can't be shut down cleanly (it's leaked in start_server).
//       Main improvements:
//       1. Server::stop(): unblock accept() (e.g. ::shutdown the listening fd) so run() returns and its thread can be joined.
//       2. Unblock the workers: each one sits in recv() until its client disconnects, so the pool's destructor can't
//          join while clients are still connected. The server has to close or shut down open client sockets first.
//       3. A way for Store to call Aof_writer::shutdown(). The overview requires every write to have stopped first,
//          so the order is: stop accepting -> workers finish -> pool joined -> writer shut down.
//       4. Replace the new/detach with a fixture (e.g. testing::Environment) that owns the server, pool and store and
//          tears them down in that order.
//       5. After shutdown the AOF is complete, so a test can read logs/e2e_tests.aof and check what each command
//          logged: SET, DEL -> "<key> _", INCR/DECR -> the new value, and a failed INCR logs nothing.
//       6. The AOF reader can also be tested.

namespace
{
    constexpr std::uint16_t PORT{23000};
    constexpr int WORKER_COUNT{4};

    // Starts the server the first time it is called. Later calls do nothing.
    void start_server()
    {
        // A function-local static is initialised exactly once, on the first call.
        [[maybe_unused]] static const bool started = []
        {
            // Next to the real log so it's easy to open and read, but never mixed into it.
            const std::filesystem::path aof_path{std::filesystem::path{Config::AOF_PATH}.parent_path() / "e2e_tests.aof"};
            std::filesystem::create_directories(aof_path.parent_path()); // logs/ is gitignored, so a fresh clone has none
            std::filesystem::remove(aof_path);                           // last run's log; the writer creates a fresh file

            // Leaked on purpose: run() loops forever, so this thread can't be joined and these must outlive it.
            Store *store = new Store{aof_path};
            Thread_pool *pool = new Thread_pool{WORKER_COUNT};
            Server *server = new Server{PORT, *pool, *store};
            std::thread{[server]
                        { server->run(); }}
                .detach();
            return true;
        }();
    }

    // Connects to the server on this machine (127.0.0.1).
    Fd connect_to_server()
    {
        start_server();
        Fd fd{socket(AF_INET, SOCK_STREAM, 0)};
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(PORT);
        inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
        connect(fd.get(), reinterpret_cast<sockaddr *>(&address), sizeof(address));
        return fd;
    }

    // Sends the bytes as given. No '\n' is added.
    // send() can send fewer bytes than asked, so loop until all are gone (or it fails).
    void send_raw(const Fd &fd, std::string_view bytes)
    {
        while (!bytes.empty())
        {
            ssize_t sent = send(fd.get(), bytes.data(), bytes.size(), 0);
            if (sent <= 0)
                return; // the test then fails on the reply it never gets
            bytes.remove_prefix(static_cast<std::size_t>(sent));
        }
    }

    // Reads one byte at a time until '\n'. Slow, but it can never read past the reply.
    std::string read_reply(const Fd &fd)
    {
        std::string reply{};
        char c{};
        while (recv(fd.get(), &c, 1, 0) == 1 && c != '\n')
            reply.push_back(c);
        return reply;
    }

    // Sends one line and returns its reply.
    std::string request(const Fd &fd, const std::string &line)
    {
        send_raw(fd, line + '\n');
        return read_reply(fd);
    }
}

TEST(ServerE2E, BadCommandKeepsConnectionOpen)
{
    Fd fd = connect_to_server();
    EXPECT_TRUE(request(fd, "GETS $a").starts_with("-ERR"));
    EXPECT_EQ(request(fd, "PING"), "+PONG");
}

TEST(ServerE2E, TwoLinesInOneSend)
{
    // One recv on the server can hold more than one command.
    Fd fd = connect_to_server();
    send_raw(fd, "SET $two :2\nGET $two\n");
    EXPECT_EQ(read_reply(fd), "+OK");
    EXPECT_EQ(read_reply(fd), ":2");
}

TEST(ServerE2E, MoreClientsThanWorkers)
{
    // One job per connection: only WORKER_COUNT clients are served at once. The rest wait in the
    // pool's queue until an earlier client disconnects. Hangs if a waiting client is never served.
    constexpr int client_count{WORKER_COUNT * 2};

    std::vector<std::thread> clients{};
    for (int c{0}; c < client_count; ++c)
    {
        clients.emplace_back([]
                             {
            Fd fd = connect_to_server();
            request(fd, "INCR $served"); }); // fd closes here, freeing the worker
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server();
    EXPECT_EQ(request(checker, "GET $served"), ":" + std::to_string(client_count));
}

TEST(ServerE2E, TwoClientsSameKey)
{
    // No ordering between clients, so a GET may see either client's SET. The only guarantee is that
    // it's one of the two values, never a mix or garbage.
    constexpr int rounds{100};

    std::vector<std::thread> clients{};
    for (const std::string value : {"$a", "$b"})
    {
        clients.emplace_back([value]
                             {
            Fd fd = connect_to_server();
            for (int i{0}; i < rounds; ++i)
            {
                request(fd, "SET $shared " + value);
                std::string reply = request(fd, "GET $shared");
                EXPECT_TRUE(reply == "$a" || reply == "$b") << reply;
            } });
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server();
    std::string final_value = request(checker, "GET $shared");
    EXPECT_TRUE(final_value == "$a" || final_value == "$b") << final_value;
}

TEST(ServerE2E, ManyClientsIncrOneKey)
{
    constexpr int client_count{WORKER_COUNT};
    constexpr int incrs_per_client{100};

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
