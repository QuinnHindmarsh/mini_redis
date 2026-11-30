#pragma once
#include <vector>

#include "keyword.h"
#include "value.h"

struct Command
{
    Keyword keyword{};
    // order args are placed in here is the order they will be passed into the function.
    //  e.g. It will always be set(args[0], args[1])
    std::vector<Value> args{};
};
