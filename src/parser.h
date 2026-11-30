#pragma once
#include "types/command.h"
#include "types/token.h"

#include <vector> // std::vector

class Parser
{
public:
    Command parse(std::vector<Token> tokens);
};
