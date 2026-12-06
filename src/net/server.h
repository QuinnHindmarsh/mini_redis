#pragma once
#include "../store/store.h" // Store
#include "../types/fd.h"    // Fd
#include "thread_pool.h"    // Thread_pool

#include <condition_variable> // std::condition_variable
#include <cstdint>            // uint16_t
#include <mutex>              // std::mutex
#include <unordered_set>

class Server
{
public:
    Server(uint16_t port, Thread_pool &pool, Store &store);

    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // move assignment

    // Accepts clients until stop() is called, then waits for every client job it submitted to finish before returning
    // Don't destroy the Server until run() has returned.
    void run();

    // Makes run() return: stops accepting, and disconnects every client, including ones still waiting in
    // the pool's queue.
    // A stopped Server can't be run again.
    void stop() noexcept;

private:
    Fd m_listen_fd{};
    Thread_pool &m_pool;
    Store &m_store;

    // Every client accepted and not yet finished, as raw descriptors, so stop() can shut them down.
    // A client job removes its descriptor (remove_client) before closing it, so every number in here is
    // still that client's open socket, never one the OS has since handed to something else.
    std::unordered_set<int> m_client_fds; // guarded by m_clients_mutex
    bool m_stop{false};                   // guarded by m_clients_mutex
    std::mutex m_clients_mutex;
    std::condition_variable m_clients_cv; // notified when m_client_fds becomes empty

    void initialise_listener(uint16_t port);

    // Called by a client job when it ends, BEFORE its socket is closed.
    void remove_client(int fd);
};
