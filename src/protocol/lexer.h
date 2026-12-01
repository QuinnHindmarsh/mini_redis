#pragma once
#include "../types/token.h" // Token

#include <string_view>
#include <vector>

namespace Lexer
{
    std::vector<Token> tokenise(std::string_view input);

}
