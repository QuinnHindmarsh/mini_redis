#pragma once
#include "../types/command.h"
#include "../types/token.h"

#include <span>



namespace Parser
{
    Command parse(std::span<const Token> tokens);

};
