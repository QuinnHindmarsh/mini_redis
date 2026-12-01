#include "../src/store/store.h"  // Store
#include "../src/types/value.h" // Value, Value_or_null

#include <gtest/gtest.h> // TEST, EXPECT_EQ

#include <variant> // std::monostate

// The store on its own: no lexer, parser or executor involved.

// a missing key gives null (monostate), which the executor turns into the "_" reply
TEST(Store, GetMissingKeyReturnsNull)
{
    const Store store{};

    EXPECT_EQ(store.get(Value{"abc"}), Value_or_null{std::monostate{}});
}

TEST(Store, SetThenGetIntValue)
{
    Store store{};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{5});
}

TEST(Store, SetThenGetStringValue)
{
    Store store{};
    store.set(Value{"a"}, Value{"hello"});

    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{"hello"});
}

// README: type is not looked at when overwriting; a string value can be replaced with an int
TEST(Store, SetOverwritesAndCanChangeType)
{
    Store store{};
    store.set(Value{1}, Value{"abc"});
    store.set(Value{1}, Value{1});

    EXPECT_EQ(store.get(Value{1}), Value_or_null{1});
}

// README design decision: keys are typed, so :1 and $1 are different keys
TEST(Store, IntKeyNotFoundByStringKey)
{
    Store store{};
    store.set(Value{1}, Value{"int key"});

    EXPECT_EQ(store.get(Value{"1"}), Value_or_null{std::monostate{}});
}

// setting $1 must not overwrite :1
TEST(Store, StringKeyDoesNotOverwriteIntKey)
{
    Store store{};
    store.set(Value{1}, Value{"int key"});
    store.set(Value{"1"}, Value{"string key"});

    EXPECT_EQ(store.get(Value{1}), Value_or_null{"int key"});
}
