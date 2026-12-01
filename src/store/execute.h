#pragma once
#include "../types/command.h" // Command
#include "store.h"            // Store

#include <string>

namespace Executor
{
    std::string execute(const Command &cmd, Store &store);
}
