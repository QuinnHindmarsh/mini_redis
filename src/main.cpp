#include <cstdint>

#include "server.h"
#include "store.h"
#include "thread_pool.h"

int main()
{
    Store store{};
    Thread_pool thread_pool{};
    uint16_t port{6379};

    Server server{port, thread_pool, store};

    return 0;
}
