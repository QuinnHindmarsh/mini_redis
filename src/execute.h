#pragma once
#include "store.h"
#include "types/command.h"

#include <string> // std::string

namespace executor
{
    std::string execute(const Command &cmd, Store &store);
}
