#pragma once
#include <string>
#include "types.h"
#include "store.h"

namespace executor
{
    std::string execute(const Command &cmd, Store &store);
}
