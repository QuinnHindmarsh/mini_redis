#include "../src/core/config.h"     // Config::AOF_PATH, Config::MAX_LINE
#include "../src/net/server.h"      // Server
#include "../src/net/thread_pool.h" // Thread_pool
#include "../src/store/store.h"     // Store
#include "../src/types/fd.h"        // Fd
#include "temp_aof.h"               // Temp_aof

#include <gtest/gtest.h> // TEST, TEST_F, testing::Test, EXPECT_EQ, EXPECT_TRUE, ASSERT_NE

#include <arpa/inet.h>  // inet_pton, htons
#include <netinet/in.h> // sockaddr_in
#include <sys/socket.h> // socket, connect, send, recv, setsockopt, sockaddr, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_RCVTIMEO
#include <sys/time.h>   // timeval
#include <sys/types.h>  // ssize_t

#include <cerrno>     // errno, EAGAIN, EWOULDBLOCK
#include <cstddef>    // std::size_t
#include <cstdint>    // std::uint16_t
#include <exception>  // std::exception
#include <filesystem> // std::filesystem::path, std::filesystem::create_directories, std::filesystem::remove
#include <memory>     // std::unique_ptr, std::make_unique
#include <string>     // std::string, std::to_string, std::string::starts_with
#include <string_view>
#include <thread> // std::thread
#include <vector>

// The ServerE2E tests share one server, so each test uses its own keys.
// It logs to logs/e2e_tests.aof, not the real log, and that file is emptied at the start of each run.
// Servers listen on port 0, so the OS picks a free port: the normal and TSan test binaries can run at the same time.

// SOMEDAY: these tests never read the AOF. ~Test_server shuts down in the order the AOF overview requires
//       (stop accepting -> workers finish -> pool joined -> the store's writer finishes), so once it returns the log
//       is complete. A test with its own Test_server (like ServerStop below) could then read that log and check what
//       each command wrote: SET, DEL -> "<key> _", INCR/DECR -> the new value, and a failed INCR writes nothing.
//       The AOF reader could be tested the same way.

namespace
{
    constexpr int WORKER_COUNT{4};

    // A real server running on its own thread, shut down cleanly when destroyed.
    // Members are declared in construction order, so after the destructor body they are destroyed in reverse:
    // the server, then the pool (joins its now idle workers), then the store (its AOF writer finishes).
    class Test_server
    {
    public:
        // Listens on a free port picked by the OS, see port()
        explicit Test_server(const std::filesystem::path &aof_path)
            : m_store{aof_path}, m_pool{WORKER_COUNT}, m_server{0, m_pool, m_store}, m_thread{[this]
                                                                                              { m_server.run(); }}
        {
        }

        ~Test_server()
        {
            m_server.stop();
            // run() returns once every client job has finished. Hangs (rather than fails) if stop() can't unblock them.
            m_thread.join();
        }

        Test_server(const Test_server &other) = delete;
        Test_server &operator=(const Test_server &other) = delete;

        std::uint16_t port() const { return m_server.port(); }

    private:
        Store m_store;
        Thread_pool m_pool;
        Server m_server;
        std::thread m_thread; // runs m_server.run()
    };

    // Starts the shared server before the first ServerE2E test and stops it after the last one.
    class ServerE2E : public testing::Test
    {
    protected:
        static void SetUpTestSuite()
        {
            try
            {
                // Next to the real log so it's easy to open and read, but never mixed into it.
                const std::filesystem::path aof_path{std::filesystem::path{Config::AOF_PATH}.parent_path() / "e2e_tests.aof"};
                std::filesystem::create_directories(aof_path.parent_path()); // logs/ is gitignored, so a fresh clone has none
                std::filesystem::remove(aof_path);                           // last run's log; the writer creates a fresh file

                s_server = std::make_unique<Test_server>(aof_path);
            }
            catch (const std::exception &e)
            {
                s_start_error = e.what();
            }
        }

        static void TearDownTestSuite()
        {
            s_server.reset(); // stops the server, see ~Test_server
        }

        // Runs before each test. A failed ASSERT here skips the test body, which would otherwise talk to no server.
        void SetUp() override
        {
            ASSERT_NE(s_server, nullptr) << "the server did not start: " << s_start_error;
        }

        // The shared server's port, for connect_to_server
        static std::uint16_t port() { return s_server->port(); }

    private:
        inline static std::unique_ptr<Test_server> s_server{};
        inline static std::string s_start_error{};
    };

    // Connects to the server on this machine (127.0.0.1).
    Fd connect_to_server(std::uint16_t port)
    {
        Fd fd{socket(AF_INET, SOCK_STREAM, 0)};

        // recv() gives up after 10 s, so a server that never replies fails the test instead of hanging it.
        constexpr timeval timeout{.tv_sec = 10, .tv_usec = 0};
        setsockopt(fd.get(), SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
        EXPECT_EQ(connect(fd.get(), reinterpret_cast<sockaddr *>(&address), sizeof(address)), 0) << "connect failed";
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

    // true if the server has ended the connection: recv() reads end of file (0), or fails because the connection
    // was reset. A timeout (EAGAIN/EWOULDBLOCK) means the connection is still open.
    bool connection_closed(const Fd &fd)
    {
        char c{};
        ssize_t received = recv(fd.get(), &c, 1, 0);
        return received == 0 || (received == -1 && errno != EAGAIN && errno != EWOULDBLOCK);
    }
}

TEST_F(ServerE2E, BadCommandKeepsConnectionOpen)
{
    Fd fd = connect_to_server(port());
    EXPECT_TRUE(request(fd, "GETS $a").starts_with("-ERR"));
    EXPECT_EQ(request(fd, "PING"), "+PONG");
}

TEST_F(ServerE2E, TwoLinesInOneSend)
{
    // One recv on the server can hold more than one command.
    Fd fd = connect_to_server(port());
    send_raw(fd, "SET $two :2\nGET $two\n");
    EXPECT_EQ(read_reply(fd), "+OK");
    EXPECT_EQ(read_reply(fd), ":2");
}

TEST_F(ServerE2E, MoreClientsThanWorkers)
{
    // One job per connection: only WORKER_COUNT clients are served at once. The rest wait in the
    // pool's queue until an earlier client disconnects. Hangs if a waiting client is never served.
    constexpr int client_count{WORKER_COUNT * 2};

    std::vector<std::thread> clients{};
    for (int c{0}; c < client_count; ++c)
    {
        clients.emplace_back([]
                             {
            Fd fd = connect_to_server(port());
            request(fd, "INCR $served"); }); // fd closes here, freeing the worker
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server(port());
    EXPECT_EQ(request(checker, "GET $served"), ":" + std::to_string(client_count));
}

TEST_F(ServerE2E, TwoClientsSameKey)
{
    // No ordering between clients, so a GET may see either client's SET. The only guarantee is that
    // it's one of the two values, never a mix or garbage.
    constexpr int rounds{100};

    std::vector<std::thread> clients{};
    for (const std::string value : {"$a", "$b"})
    {
        clients.emplace_back([value]
                             {
            Fd fd = connect_to_server(port());
            for (int i{0}; i < rounds; ++i)
            {
                request(fd, "SET $shared " + value);
                std::string reply = request(fd, "GET $shared");
                EXPECT_TRUE(reply == "$a" || reply == "$b") << reply;
            } });
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server(port());
    std::string final_value = request(checker, "GET $shared");
    EXPECT_TRUE(final_value == "$a" || final_value == "$b") << final_value;
}

TEST_F(ServerE2E, ManyClientsIncrOneKey)
{
    constexpr int client_count{WORKER_COUNT};
    constexpr int incrs_per_client{100};

    std::vector<std::thread> clients{};
    for (int c{0}; c < client_count; ++c)
    {
        clients.emplace_back([]
                             {
            Fd fd = connect_to_server(port());
            for (int i{0}; i < incrs_per_client; ++i)
                request(fd, "INCR $counter"); });
    }
    for (std::thread &t : clients)
        t.join();

    Fd checker = connect_to_server(port());
    EXPECT_EQ(request(checker, "GET $counter"), ":" + std::to_string(client_count * incrs_per_client));
}

// README: a line longer than the max (16 KiB) with no '\n' gets -ERR, and the connection is closed.
TEST_F(ServerE2E, LineTooLongGetsErrThenDisconnects)
{
    Fd fd = connect_to_server(port());
    // MAX_LINE + 1 bytes and no '\n' at all, so it is too long whether or not the max counts the '\n'
    send_raw(fd, std::string(Config::MAX_LINE + 1, 'a'));
    EXPECT_TRUE(read_reply(fd).starts_with("-ERR"));
    EXPECT_TRUE(connection_closed(fd));
}

// Server::stop() disconnects every client, both the ones being served and the ones still waiting in the pool's
// queue, so the server can be shut down while clients are connected. Hangs (rather than fails) if it can't.
TEST(ServerStop, DisconnectsConnectedClients)
{
    const Temp_aof aof{};
    std::vector<Fd> clients{};
    {
        Test_server server{aof.path()}; // its own server, so the shared ServerE2E one is unaffected

        for (int c{0}; c < WORKER_COUNT; ++c)
        {
            clients.push_back(connect_to_server(server.port()));
            EXPECT_EQ(request(clients.back(), "PING"), "+PONG"); // a reply means a worker is now serving this client
        }
        // Every worker is busy, so this client waits in the pool's queue (or, if stop() wins the race, in the
        // listening socket's backlog, where shutting the listener down resets it).
        clients.push_back(connect_to_server(server.port()));
    } // ~Test_server: stop(), wait for run() to return, then destroy the server, pool and store

    for (const Fd &fd : clients)
    {
        EXPECT_TRUE(connection_closed(fd));
    }
}
