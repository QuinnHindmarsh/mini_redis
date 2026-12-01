#include "../net/server.h"      // Server
#include "../net/thread_pool.h" // Thread_pool
#include "../store/store.h"     // Store

#include <cstdint>  // uint16_t
#include <iostream> // std::cout

int main()
{
    Store store{};
    Thread_pool thread_pool{};
    uint16_t port{6379};

    // TODO: the constructor throws Error (e.g. SERVER003 when the port is in use). Uncaught, that calls
    //       std::terminate. Catch const Error &, print e.what() to std::cerr, return 1.
    Server server{port, thread_pool, store};

    // TODO: debug message. Something like "listening on port 6379" is more useful.
    std::cout << "It got this far?" << '\n';
    server.run();

    return 0;
}
