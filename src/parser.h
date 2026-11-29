#pragma once
#include "types.h"
#include "vector"

class Parser
{
public:
    Command parse(std::vector<Token> tokens);
};
