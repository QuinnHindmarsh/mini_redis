#pragma once
#include <vector>
#include <string>
#include "types.h"
class Lexer
{
public:
    std::vector<Token> tokensise(std::string input);
};
