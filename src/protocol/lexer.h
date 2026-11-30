#pragma once
#include "../types/token.h"

#include <string>
#include <vector>

class Lexer
{
public:
    std::vector<Token> tokensise(std::string input);
};
