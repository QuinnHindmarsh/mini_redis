#include "../net/server.h"      // Server
#include "../net/thread_pool.h" // Thread_pool
#include "../store/store.h"     // Store
#include "config.h"             // Config::PORT, Config::THREAD_COUNT

#include <exception> // std::exception
#include <iostream>  // std::cout, std::cerr

int main()
{
    try
    {
        // Destroyed in reverse order: server, then pool (joins the workers), then store (its AOF writer finishes last).
        Store store{};
        Thread_pool thread_pool{Config::THREAD_COUNT};
        Server server{Config::PORT, thread_pool, store};

        std::cout << "listening on port " << Config::PORT << '\n';

        // SOMEDAY: nothing calls server.stop() yet, so run() never returns and Ctrl+C kills the process mid-write.
        //       A thread waiting for SIGINT/SIGTERM (e.g. with sigwait) could call stop(); run() then returns once
        //       every client is done, and the destructors above shut everything down in order.
        server.run();
    }
    catch (const std::exception &e)
    {
        // Startup failures land here instead of calling std::terminate, e.g. "SERVER003 Could not bind the
        // listening socket to the port: Address already in use". Error inherits from std::exception, and
        // std::thread throws std::system_error when the pool can't start a worker.
        std::cerr << "mini_redis: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
