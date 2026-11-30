#pragma once
#include "../types/token.h"

#include <string_view>
#include <vector>

namespace Lexer
{
    // Throws std::invalid_argument on malformed input (unknown keyword, bad integer, unterminated quote, ...).
    std::vector<Token> tokenise(std::string_view input);
}
