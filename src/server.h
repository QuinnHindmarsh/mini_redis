#pragma once
#include "store.h"
#include "thread_pool.h"

#include <cstdint> // uint16_t
#include <string>  // std::string

class Server
{
public:
    Server(uint16_t port, Thread_pool &pool, Store &store);

    ~Server();

    // TODO: implement later
    Server(const Server &other) = delete; // copy constructor
    Server(Server &&other) = delete;      // move constructor

    Server &operator=(const Server &other) = delete; // copy assignment
    Server &operator=(Server &&other) = delete;      // copy assignment

private:
    int m_listen_fd{-1};
    Thread_pool &m_pool;
    Store &m_store;

    // string as std::system_error is used which doesnt take string views.
    [[noreturn]] void throw_error(std::string s);

    static void handle_client(int client_fd, Store &store); // main event loop, one for each client. controls the flow of the program
    void initialise_listener(uint16_t port);
};
