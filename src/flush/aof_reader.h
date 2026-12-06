#pragma once
#include "../core/config.h"   // Config::AOF_PATH
#include "../types/command.h" // Command

#include <filesystem> // std::filesystem::path
#include <vector>

namespace Aof_reader
{
    // Each "<key> <value>" line becomes SET key value; each "<key> _" line becomes DEL key.
    // A missing file returns no commands (first run).
    // Throws AOF001 on any line the writer couldn't have produced (including a final line cut off by a crash).
    std::vector<Command> to_commands(const std::filesystem::path &path = Config::AOF_PATH);
}
