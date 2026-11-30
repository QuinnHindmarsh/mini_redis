#include "../net/server.h"
#include "../net/thread_pool.h"
#include "../store/store.h"

#include <cstdint> // uint16_t
#include <iostream>

int main()
{
    Store store{};
    Thread_pool thread_pool{};
    uint16_t port{6379};

    Server server{port, thread_pool, store};

    std::cout << "It got this far?" << '\n';

    return 0;
}
