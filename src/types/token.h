#pragma once
#include "keyword.h" // Keyword
#include "value.h"   // Value

#include <variant> // std::variant

using Token = std::variant<Keyword, Value>;
