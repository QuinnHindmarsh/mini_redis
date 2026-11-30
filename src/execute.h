#pragma once
#include "store.h"
#include "types/command.h"

#include <string>

namespace executor
{
    std::string execute(const Command &cmd, Store &store);
}
