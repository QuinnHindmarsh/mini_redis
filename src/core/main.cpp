#include "../net/server.h"
#include "../net/thread_pool.h"
#include "../store/store.h"

#include <cstdint> // uint16_t

int main()
{
    Store store{};
    Thread_pool thread_pool{};
    uint16_t port{6379};

    Server server{port, thread_pool, store};

    return 0;
}

