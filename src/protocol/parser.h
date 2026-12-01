#pragma once
#include "../types/command.h" // Command
#include "../types/token.h"   // Token

#include <span>

namespace Parser
{
    Command parse(std::span<const Token> tokens);
}
