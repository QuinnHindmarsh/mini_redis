#pragma once
#include <algorithm> // std::ranges::equal
#include <array>
#include <cctype>     // std::toupper
#include <cstddef>    // std::size_t
#include <functional> // std::ranges::equal_to, std::identity
#include <optional>
#include <string_view>
#include <utility> // std::to_underlying

enum class Keyword : std::size_t
{
    ping,
    set,
    get,
    del,
    exists,
    type,
    incr,
    decr,
    num_keywords
};

namespace Keyword_util
{

    inline constexpr std::array<std::size_t, 8> arg_count{/* ping */ 0,
                                                          /* set */ 2,
                                                          /* get */ 1,
                                                          /* del */ 1,
                                                          /* exists */ 1,
                                                          /* type */ 1,
                                                          /* incr */ 1,
                                                          /* decr */ 1}; // excludes num_keywords
    inline constexpr std::array<std::string_view, 8> names{/* ping */ "PING",
                                                           /* set */ "SET",
                                                           /* get */ "GET",
                                                           /* del */ "DEL",
                                                           /* exists */ "EXISTS",
                                                           /* type */ "TYPE",
                                                           /* incr */ "INCR",
                                                           /* decr */ "DECR"};

    // Enforces both arrays are updated when new keywords are added
    // arg_count[i] is the amount of args for the ith keyword in Keyword. Order matters.
    static_assert(arg_count.size() == std::to_underlying(Keyword::num_keywords));
    static_assert(names.size() == std::to_underlying(Keyword::num_keywords));

    // Keywords are case-insensitive: "get", "Get" and "GET" all give Keyword::get.
    inline std::optional<Keyword> from_string_optional(std::string_view s)
    {
        // names are all uppercase, so upper-casing each char of s as it is compared (a projection) makes the
        // match case-insensitive without copying s. unsigned char: std::toupper is UB for negative chars.
        const auto to_upper = [](unsigned char c)
        { return static_cast<char>(std::toupper(c)); };

        for (std::size_t i{0}; i < names.size(); ++i)
        {
            if (std::ranges::equal(names[i], s, std::ranges::equal_to{}, std::identity{}, to_upper))
            {
                return static_cast<Keyword>(i);
            }
        }
        return std::nullopt;
    }
}
