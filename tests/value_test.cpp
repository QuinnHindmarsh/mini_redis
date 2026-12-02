#include "../src/types/value.h" // Value, Value_or_null, Value_util::to_string, Value_util::Value_type, Value_util::to_value_type, Value_util::value_type_to_string

#include <gtest/gtest.h> // TEST, EXPECT_EQ

#include <cstdint> // int64_t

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

// ---------- Value_type ----------

TEST(ValueToValueType, Int)
{
    EXPECT_EQ(Value_util::to_value_type(Value{5}), Value_util::Value_type::int64);
}

TEST(ValueToValueType, String)
{
    EXPECT_EQ(Value_util::to_value_type(Value{"5"}), Value_util::Value_type::string);
}

TEST(ValueToValueType, Null)
{
    EXPECT_EQ(Value_util::to_value_type(Value_or_null{}), Value_util::Value_type::none);
}

TEST(ValueToValueType, NullableHoldingInt)
{
    EXPECT_EQ(Value_util::to_value_type(Value_or_null{int64_t{5}}), Value_util::Value_type::int64);
}

// TYPE replies use '+' (a keyword), not ':'/'$' (a value); missing is '_' like GET
TEST(ValueTypeToString, AllTypes)
{
    EXPECT_EQ(Value_util::value_type_to_string(Value_util::Value_type::int64), "+int");
    EXPECT_EQ(Value_util::value_type_to_string(Value_util::Value_type::string), "+string");
    EXPECT_EQ(Value_util::value_type_to_string(Value_util::Value_type::none), "_");
}

// constexpr, so the reply text can be checked at compile time
static_assert(Value_util::value_type_to_string(Value_util::Value_type::int64) == "+int");
