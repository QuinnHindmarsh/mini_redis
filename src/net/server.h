#pragma once
#include "../store/store.h" // Store
#include "fd.h"             // Fd
#include "thread_pool.h"    // Thread_pool

#include <cstdint> // uint16_t
#include <string>

class Server
{
public:
    Server(uint16_t port, Thread_pool &pool, Store &store);

    // SOON: implement later
    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // move assignment

    void run(); // loops forever accepting clients

private:
    Fd m_listen_fd{};
    Thread_pool &m_pool;
    Store &m_store;

    // string as std::system_error is used which doesn't take string views.
    [[noreturn]] void throw_error(const std::string &s);

    void initialise_listener(uint16_t port);
};
