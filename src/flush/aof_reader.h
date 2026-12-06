#pragma once
#include "../core/config.h"   // Config::AOF_PATH
#include "../types/command.h" // Command

#include <filesystem> // std::filesystem::path
#include <vector>

namespace Aof_reader
{
    // Reads the AOF at path and returns the commands that rebuild the store, in file order.
    // A missing file returns no commands (first run). Malformed lines are reported to stderr and skipped.
    std::vector<Command> to_commands(const std::filesystem::path &path = Config::AOF_PATH);
}
