#pragma once
#include <algorithm> // std::ranges::transform
#include <array>
#include <cctype>  // std::toupper
#include <cstddef> // std::size_t
#include <optional>
#include <string>
#include <string_view>
#include <utility> // std::to_underlying

enum class Keyword : size_t
{
    set,
    get,
    num_keywords
};

namespace Keyword_util
{

    // TODO: namespace-scope constexpr in a header gives each .cpp its own copy. Use inline constexpr, as value.h already does.
    inline constexpr std::array<size_t, 2> arg_count{/* set */ 2, /* get */ 1}; // excludes num_keywords
    inline constexpr std::array<std::string_view, 2> names{/* set */ "SET", /* get */ "GET"};

    // Enforces both arrays are updated when new keywords are added
    // arg_count[i] is the amount of args for the ith keyword in Keyword. Order matters.
    static_assert(arg_count.size() == std::to_underlying(Keyword::num_keywords));
    static_assert(names.size() == std::to_underlying(Keyword::num_keywords));

    inline std::optional<Keyword> from_string_optional(std::string s)
    {

        std::ranges::transform(s, s.begin(), [](unsigned char c)
                               { return std::toupper(c); });

        for (size_t i{0}; i < names.size(); ++i)
        {
            if (names[i] == s)
            {
                return static_cast<Keyword>(i);
            }
        }
        return std::nullopt;
    }
}
