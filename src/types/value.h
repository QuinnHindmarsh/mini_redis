#pragma once
#include "error.h" // Error, Error_code

#include <charconv>     // std::from_chars
#include <cstddef>      // std::size_t
#include <cstdint>      // int64_t
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <system_error> // std::errc
#include <type_traits>  // std::is_same_v, std::decay_t
#include <utility>      // std::unreachable
#include <variant>      // std::variant, std::monostate, std::visit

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

    // for hiding
    // SOMDAY: an unnamed namespace in a header gives every .cpp that includes it its own copy of these lambdas, so the
    //       inline functions below differ between .cpp files (technically an ODR violation). A named `detail` namespace hides them just as well.
    namespace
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
        return std::visit(to_string_lambda, v);
    }

    inline std::string to_string(const Value_or_null &v)
    {
        return std::visit(to_string_lambda, v);
    }

    // Formats a value as it would be typed in a request, so the lexer reads it back unchanged.
    // Strings are always quoted, with \ -> \\ and " -> \" escaped. Ints are :n, null is _.
    inline std::string to_request_string(const Value &v)
    {
        return std::visit(to_request_string_lambda, v);
    }

    inline std::string to_request_string(const Value_or_null &v)
    {
        return std::visit(to_request_string_lambda, v);
    }

    // SOMETIME: somewhat repeated code in the lexer - some differences so I cant slot it in 1:1 but there is definitelly a dedupe solution. Dont pay the code in here to much attention. Lexer solution is overall better.
    //  Inverse of to_request_string for a Value. Raw text in, value out:
    //    :-5          -> -5
    //    $"a \"b\""   -> a "b"
    //  Only accepts what to_request_string produces: strings must be quoted, and only \\ and \" may be escaped.
    //  Null ("_") is not a Value, so check for it before calling.
    //  Throws VALUE001 if the integer doesn't fit in int64_t, VALUE002 for anything else malformed.
    inline Value of_string(std::string_view text)
    {
        if (text.starts_with(':'))
        {
            const std::string_view digits{text.substr(1)};
            int64_t n{};
            const auto [end, ec]{std::from_chars(digits.data(), digits.data() + digits.size(), n)};
            if (ec == std::errc::result_out_of_range)
            {
                throw Error{Error_code::value_out_of_range, text};
            }
            if (ec != std::errc{} || end != digits.data() + digits.size())
            {
                throw Error{Error_code::value_malformed, text};
            }
            return n;
        }

        // Shortest valid string is $"x"
        if (text.size() < 4 || !text.starts_with("$\"") || !text.ends_with('"'))
        {
            throw Error{Error_code::value_malformed, text};
        }

        const std::string_view body{text.substr(2, text.size() - 3)}; // between the quotes
        std::string out{};
        out.reserve(body.size());
        for (std::size_t i{0}; i < body.size(); ++i)
        {
            char c{body[i]};
            if (c == '"')
            {
                throw Error{Error_code::value_malformed, text}; // unescaped quote before the end
            }
            if (c == '\\')
            {
                ++i;
                if (i == body.size() || (body[i] != '\\' && body[i] != '"'))
                {
                    throw Error{Error_code::value_malformed, text}; // escapes the closing quote, or escapes a normal char
                }
                c = body[i];
            }
            out.push_back(c);
        }
        return out;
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
