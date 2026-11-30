#pragma once
#include "../types/command.h"
#include "store.h"

#include <string>

namespace executor
{
    std::string execute(const Command &cmd, Store &store);
}
