#pragma once
#include <variant>
#include <cstdint>
#include <string>
#include <vector>

using Value = std::variant<std::int64_t, std::string>;

template <typename V>
struct with_null;

template <typename... Ts>
struct with_null<std::variant<Ts...>>
{
    using type = std::variant<std::monostate, Ts...>;
};

template <typename V>
using with_null_t = typename with_null<V>::type;

// Implicitly inlines the Value variant. Automatically updates when new types are added to Value.
// Value_or_null v{} will initalise to monostate which represents null
using Value_or_null = with_null_t<Value>;

enum class Keyword
{
    set,
    get,
    keyword_count
};

struct Command
{
    Keyword keyword{};
    //order args are placed in here is the order they will be passed into the function. 
    // e.g. It will always be set(args[0], args[1])
    std::vector<Value> args{};
};

using Token = std::variant<Keyword, Value>;
