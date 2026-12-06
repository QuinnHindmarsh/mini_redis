#include "../flush/aof_reader.h" // Aof_reader::to_commands
#include "../net/server.h"        // Server
#include "../net/thread_pool.h"   // Thread_pool
#include "../store/store.h"       // Store::restore
#include "../types/command.h"     // Command
#include "config.h"               // Config::PORT, Config::THREAD_COUNT

#include <iostream> // std::cout
#include <vector>

int main()
{
    // Read the whole AOF before the store exists, then load it in before any client can connect.
    // Throws AOF001 on a malformed line (see the SOMEDAY below about catching Error here).
    const std::vector<Command> commands{Aof_reader::to_commands()};

    Store store{};
    store.restore(commands);
    std::cout << "restored " << commands.size() << " ops from the AOF\n";

    Thread_pool thread_pool{Config::THREAD_COUNT};

    // SOMEDAY: the constructor throws Error (e.g. SERVER003 when the port is in use). Uncaught, that calls
    //       std::terminate. Catch const Error &, print e.what() to std::cerr, return 1.
    Server server{Config::PORT, thread_pool, store};

    std::cout << "listening on port " << Config::PORT << '\n';
    server.run();

    return 0;
}
