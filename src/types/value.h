#pragma once
#include <cstdint>     // int64_t
#include <string>      // std::string, std::to_string
#include <type_traits> // std::is_same_v, std::decay_t
#include <variant>     // std::variant, std::monostate, std::visit
#include <utility>     // std::to_underlying

using Value = std::variant<int64_t, std::string>;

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
// Value_or_null v{} will initialise to monostate which represents null
using Value_or_null = with_null_t<Value>;

namespace Value_util
{
    enum class Value_type
    {
        none,
        int64,
        string,
        ENUM_LENGTH,
    };

    // Value type should always have exactly more less elements then Value (Value doesnt contain none or ENUM_LENGTH)
    static_assert(std::variant_size_v<Value> == std::to_underlying(Value_type::ENUM_LENGTH) - 1);

    inline constexpr auto to_string_lambda{
        [](const auto &x) -> std::string
        {
            using T = std::decay_t<decltype(x)>;

            if constexpr (std::is_same_v<T, std::monostate>)
            {
                return "_";
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                return "$" + x;
            }
            else if constexpr (std::is_same_v<T, int64_t>)
            {
                return ":" + std::to_string(x);
            }
            else
            {
                static_assert(false, "unhandled type in value");
            }
        }};

    inline constexpr auto to_value_type_lambda{
        [](const auto &x) -> Value_type
        {
            using T = std::decay_t<decltype(x)>;

            if constexpr (std::is_same_v<T, std::monostate>)
            {
                return Value_type::none;
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                return Value_type::string;
            }
            else if constexpr (std::is_same_v<T, int64_t>)
            {
                return Value_type::int64;
            }
            else
            {
                static_assert(false, "unhandled type in value");
            }
        }};

    inline std::string to_string(const Value &v)
    {
        return std::visit(to_string_lambda, v);
    }

    inline std::string to_string(const Value_or_null &v)
    {
        return std::visit(to_string_lambda, v);
    }

    inline Value_or_null value_to_value_or_null(const Value &v)
    {
        return std::visit([](const auto &x)
                          { return Value_or_null{x}; }, v);
    }

    inline Value_type to_value_type(const Value &v)
    {
        return std::visit(to_value_type_lambda, v);
    }

    inline Value_type to_value_type(const Value_or_null &v)
    {
        return std::visit(to_value_type_lambda, v);
    }

}
