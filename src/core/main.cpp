#include "../net/server.h"      // Server
#include "../net/thread_pool.h" // Thread_pool
#include "../store/store.h"     // Store
#include "config.h"              // Config::PORT, Config::THREAD_COUNT

#include <iostream> // std::cout

int main()
{
    Store store{};
    Thread_pool thread_pool{Config::THREAD_COUNT};

    // SOMEDAY: the constructor throws Error (e.g. SERVER003 when the port is in use). Uncaught, that calls
    //       std::terminate. Catch const Error &, print e.what() to std::cerr, return 1.
    Server server{Config::PORT, thread_pool, store};

    std::cout << "listening on port " << Config::PORT << '\n';
    server.run();

    return 0;
}
