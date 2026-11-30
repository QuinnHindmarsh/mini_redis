#pragma once
#include <array>
#include <cstddef> // size_t
#include <utility> // std::to_underlying()

enum class Keyword : size_t
{
    set,
    get,
    num_keywords
};

namespace Keyword_util
{

    constexpr std::array<size_t, 2> arg_count{/* set */ 2, /*get */ 1}; // excludes num_keywords

    // Enforces it is updated when a new keyword is added.
    // arg_count[i] is the amount of args for the ith keyword in Keyword. Order matters.
    static_assert(arg_count.size() == std::to_underlying(Keyword::num_keywords));
}
