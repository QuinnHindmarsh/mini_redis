#include "../src/types/value.h" // Value, Value_util::to_string

#include <gtest/gtest.h> // TEST, EXPECT_EQ

// Plain int/string/null formatting is covered by the ExecutorGet tests.

// Strings are printed raw, so a reply like "$a b" cannot be sent back as a key unchanged.
// If replies start quoting strings, update these tests.

TEST(ValueToString, NoQuotesAddedAroundSpaces)
{
    EXPECT_EQ(Value_util::to_string(Value{"a b"}), "$a b");
}

TEST(ValueToString, InnerQuotesNotEscaped)
{
    EXPECT_EQ(Value_util::to_string(Value{R"(say "hi")"}), R"($say "hi")");
}
