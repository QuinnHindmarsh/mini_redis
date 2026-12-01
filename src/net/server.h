#pragma once
#include "../store/store.h" // Store
#include "../types/error.h" // Error_code
#include "fd.h"             // Fd
#include "thread_pool.h"    // Thread_pool

#include <cstdint> // uint16_t

class Server
{
public:
    Server(uint16_t port, Thread_pool &pool, Store &store);

    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // move assignment

    void run(); // loops forever accepting clients

private:
    Fd m_listen_fd{};
    Thread_pool &m_pool;
    Store &m_store;

    // throws Error with code, using errno's text as the detail
    // TODO: uses no members, so it can be a free function in an anonymous namespace in server.cpp.
    //       Then this header no longer needs error.h.
    [[noreturn]] void throw_error(Error_code code);

    void initialise_listener(uint16_t port);
};
