#pragma once
#include <variant>

#include "keyword.h"
#include "value.h"

using Token = std::variant<Keyword, Value>;
