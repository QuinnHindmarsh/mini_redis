#pragma once
#include "keyword.h"
#include "value.h"

#include <variant> // std::variant

using Token = std::variant<Keyword, Value>;
