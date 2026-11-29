#pragma once
#include <string>
#include "types.h"
#include "store.h"
class execute
{
public:
    std::string execute_command(const Command &cmd, Store &store);
};
