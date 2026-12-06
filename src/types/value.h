#pragma once
#include <cstdint>     // int64_t
#include <string>      // std::string, std::to_string
#include <string_view> // std::string_view
#include <type_traits> // std::is_same_v, std::decay_t
#include <utility>     // std::move, std::unreachable
#include <variant>     // std::variant, std::monostate, std::visit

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

// Value with std::monostate (null) added at the front. Automatically updates when new types are added to Value.
// Value_or_null v{} will initialise to monostate, which represents null.
using Value_or_null = with_null_t<Value>;

namespace Value_util
{

    enum class Value_type
    {
        none,
        int64,
        string,
    };

    // Helpers for the functions below; not meant to be used directly.
    // A named namespace, not an unnamed one: an unnamed namespace in a header gives every .cpp its own copy of these
    // lambdas, so the inline functions below would differ between .cpp files (an ODR violation).
    namespace detail
    {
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

        // Like to_string_lambda, but strings are quoted and escaped so the lexer reads them back unchanged.
        inline constexpr auto to_request_string_lambda{
            [](const auto &x) -> std::string
            {
                using T = std::decay_t<decltype(x)>;

                if constexpr (std::is_same_v<T, std::string>)
                {
                    std::string out{"$\""};
                    out.reserve(x.size() + 3); // $, two quotes; escapes may grow it further
                    for (const char c : x)
                    {
                        if (c == '\\' || c == '"')
                        {
                            out.push_back('\\');
                        }
                        out.push_back(c);
                    }
                    out.push_back('"');
                    return out;
                }
                else
                {
                    // ints and null are written the same in requests and replies
                    return to_string_lambda(x);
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

    }

    inline std::string to_string(const Value &v)
    {
        return std::visit(detail::to_string_lambda, v);
    }

    inline std::string to_string(const Value_or_null &v)
    {
        return std::visit(detail::to_string_lambda, v);
    }

    // Formats a value as it would be typed in a request, so the lexer reads it back unchanged.
    // Strings are always quoted, with \ -> \\ and " -> \" escaped. Ints are :n, null is _.
    inline std::string to_request_string(const Value &v)
    {
        return std::visit(detail::to_request_string_lambda, v);
    }

    inline std::string to_request_string(const Value_or_null &v)
    {
        return std::visit(detail::to_request_string_lambda, v);
    }

    inline Value_or_null value_to_value_or_null(const Value &v)
    {
        return std::visit([](const auto &x)
                          { return Value_or_null{x}; }, v);
    }

    // For a Value the caller no longer needs: a string is moved into the result instead of copied.
    inline Value_or_null value_to_value_or_null(Value &&v)
    {
        // visiting an rvalue variant passes x as an rvalue reference, so std::move(x) moves the held value out
        return std::visit([](auto &&x)
                          { return Value_or_null{std::move(x)}; }, std::move(v));
    }

    inline Value_type to_value_type(const Value &v)
    {
        return std::visit(detail::to_value_type_lambda, v);
    }

    inline Value_type to_value_type(const Value_or_null &v)
    {
        return std::visit(detail::to_value_type_lambda, v);
    }

    // No default: so -Wswitch -Werror fails the build if a new Value_type isn't handled here.
    inline constexpr std::string_view value_type_to_string(Value_type vt)
    {
        switch (vt)
        {
        case Value_type::none:
            return "_";
        case Value_type::string:
            return "+string";
        case Value_type::int64:
            return "+int";
        }
        std::unreachable(); // Only reachable if vt holds a value outside the enum (e.g. a bad cast).
    }

}
