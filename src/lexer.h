#pragma once
#include "types/token.h"

#include <string> // std::string
#include <vector> // std::vector

class Lexer
{
public:
    std::vector<Token> tokensise(std::string input);
};
