#pragma once
#include "../core/config.h"   // Config::AOF_PATH
#include "../types/command.h" // Command

#include <filesystem> // std::filesystem::path
#include <vector>

namespace Aof_reader
{
    // A missing file returns no commands (first run).
    std::vector<Command> to_commands(const std::filesystem::path &path = Config::AOF_PATH);
}
