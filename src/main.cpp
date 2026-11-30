#include "server.h"
#include "store.h"
#include "thread_pool.h"

#include <cstdint> // uint16_t

int main()
{
    Store store{};
    Thread_pool thread_pool{};
    uint16_t port{6379};

    Server server{port, thread_pool, store};

    return 0;
}
