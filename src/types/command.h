#pragma once
#include "keyword.h" // Keyword
#include "value.h"   // Value

#include <vector>

struct Command
{
    Keyword keyword{};
    // Args are stored in the order they are passed to the store function,
    // e.g. SET always calls set(args[0], args[1]).
    std::vector<Value> args{};
};
