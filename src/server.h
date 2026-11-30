#include <cstdint>
#include "store.h"
#include "thread_pool.h"
class Server
{

    Server(uint16_t port, Thread_pool &pool, Store &store);

    ~Server();

    Server(const Server &other); // copy constructor
    Server(Server &&other);      // move constructor

    Server operator=(const Server &other); // copy assignment
    Server operator=(Server &&other);      // copy assignment

private:
    int m_listen_fd{};
    Thread_pool &m_pool;
    Store &m_store;

    static void handle_client(int client_fd, Store &store); // main event loop, one for each client. controls the flow of the program
};
