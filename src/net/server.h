#pragma once
#include "../store/store.h" // Store
#include "thread_pool.h"    // Thread_pool

#include <cstdint> // uint16_t
#include <string>

// TODO: RAII class for FDs

class Server
{
public:
    Server(uint16_t port, Thread_pool &pool, Store &store);

    ~Server();

    // TODO: implement later
    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // move assignment

private:
    int m_listen_fd{-1};
    Thread_pool &m_pool;
    Store &m_store;

    // string as std::system_error is used which doesn't take string views.
    [[noreturn]] void throw_error(std::string s);

    void handle_client(int client_fd); // main event loop, one for each client. controls the flow of the program
    void initialise_listener(uint16_t port);
};
