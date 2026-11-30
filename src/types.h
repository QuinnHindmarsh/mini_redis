#pragma once
#include <variant>
#include <cstdint>
#include <string>
#include <vector>
using Value = std::variant<std::int64_t, std::string>;

enum class Keyword
{
    set,
    get,
    keyword_count
};

struct Command
{
    Keyword keyword{};
    std::vector<Value> args{};
};

using Token = std::variant<Keyword, Value>;
