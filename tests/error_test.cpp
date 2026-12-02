#include "../src/types/error.h" // Error, Error_code, Error_util::id

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_STREQ, EXPECT_TRUE

#include <string_view>
#include <unordered_set>
#include <utility> // std::to_underlying

// Every -ERR reply is "-ERR " + what(), so these strings are exactly what a client sees.

TEST(Error, MessageWithDetail)
{
    const Error e{Error_code::lexer_unknown_keyword, "GETS"};

    EXPECT_STREQ(e.what(), "LEXER006 unknown keyword: GETS");
}

// no detail means no trailing ": "
TEST(Error, MessageWithoutDetail)
{
    const Error e{Error_code::parser_empty_command};

    EXPECT_STREQ(e.what(), "PARSER001 command is empty");
}

// Thrown by the Thread_pool constructor, never sent to a client, but what() should still be well formed.
TEST(Error, ZeroWorkersMessage)
{
    const Error e{Error_code::thread_pool_zero_workers};

    EXPECT_EQ(e.code(), Error_code::thread_pool_zero_workers);
    EXPECT_STREQ(e.what(), "THREAD001 The thread pool must contain at least 1 worker");
}

// Catches a copy-pasted id when a new code is added.
// Error_code::count is the number of real codes, so this covers new codes automatically.
TEST(Error, IdsAreUnique)
{
    std::unordered_set<std::string_view> seen{};
    for (int i{0}; i < std::to_underlying(Error_code::count); ++i)
    {
        const std::string_view id{Error_util::id(static_cast<Error_code>(i))};
        EXPECT_TRUE(seen.insert(id).second) << "duplicate id: " << id;
    }
}
