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

    Server server{port, thread_pool, store};

    std::cout << "It got this far?" << '\n';
    server.run();

    return 0;
}
