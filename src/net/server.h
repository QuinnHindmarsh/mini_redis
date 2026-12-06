#pragma once
#include "../store/store.h" // Store
#include "../types/fd.h"    // Fd
#include "thread_pool.h"    // Thread_pool

#include <condition_variable> // std::condition_variable
#include <cstdint>            // std::uint16_t
#include <mutex>              // std::mutex
#include <unordered_set>
#include <utility> // std::move

// pool and store must outlive the Server. run() and stop() are meant to be called from different threads.
class Server
{
public:
    // port 0 lets the OS pick a free port; port() then says which one it picked.
    Server(std::uint16_t port, Thread_pool &pool, Store &store);

    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // move assignment

    // Accepts clients until stop() is called. Before returning it waits for every client job it
    // submitted to finish, so once run() returns no worker touches this Server again.
    // The pool must keep running until then: the wait needs the workers to finish those jobs.
    void run();

    // Makes run() return: stops accepting and disconnects every client, including ones still waiting
    // in the pool's queue. Safe to call from any thread, before or during run(), more than once.
    void stop();

    // The port the server is listening on.
    std::uint16_t port() const { return m_port; }

private:
    // One accepted client: owns its socket and its entry in m_client_fds, so the two can't come apart.
    // The destructor body runs before the Fd member is destroyed, so the entry is removed before the socket
    // closes. That holds even if the client's job never runs (e.g. the pool dropped it): destroying the job
    // destroys this.
    class Client_connection
    {
    public:
        // fd must already be in server.m_client_fds
        Client_connection(Server &server, Fd fd) noexcept : m_server{server}, m_fd{std::move(fd)} {}

        ~Client_connection()
        {
            if (m_fd.is_valid()) // a moved-from connection owns nothing
            {
                m_server.remove_client(m_fd.get());
            }
        }

        // Movable (the job lambda is moved into the pool), not copyable: Fd isn't.
        Client_connection(Client_connection &&other) noexcept = default;
        Client_connection &operator=(Client_connection &&other) = delete;

        const Fd &fd() const noexcept { return m_fd; }

    private:
        Server &m_server;
        Fd m_fd;
    };

    Fd m_listen_fd{};
    std::uint16_t m_port{};
    Thread_pool &m_pool;
    Store &m_store;

    // Every client accepted and not yet finished, as raw descriptors, so stop() can disconnect them.
    // Each Client_connection removes its descriptor from here before closing it, so stop() never touches a
    // descriptor number the OS has already handed out again.
    std::unordered_set<int> m_client_fds{}; // guarded by m_clients_mutex
    bool m_stopping{false};                 // guarded by m_clients_mutex
    std::mutex m_clients_mutex{};
    std::condition_variable m_clients_cv{}; // notified when m_client_fds becomes empty

    void initialise_listener(std::uint16_t port);

    void accept_clients(); // the accept loop of run()

    void wait_for_clients(); // blocks until m_client_fds is empty

    void remove_client(int fd);
};
