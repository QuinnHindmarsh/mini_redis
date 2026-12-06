#include "../src/store/store.h"  // Store
#include "../src/types/error.h" // Error_code
#include "../src/types/value.h" // Value, Value_or_null, Value_util::Value_type
#include "expect_error.h"       // EXPECT_ERROR
#include "temp_aof.h"           // Temp_aof

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_TRUE, EXPECT_FALSE

#include <cstdint> // int64_t
#include <limits>  // std::numeric_limits
#include <variant> // std::monostate

// The store on its own: no lexer, parser or executor involved.

// a missing key gives null (monostate), which the executor turns into the "_" reply
TEST(Store, GetMissingKeyReturnsNull)
{
    const Temp_aof aof{};
    const Store store{aof.path()};

    EXPECT_EQ(store.get(Value{"abc"}), Value_or_null{std::monostate{}});
}

TEST(Store, SetThenGetIntValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{5});
}

TEST(Store, SetThenGetStringValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"hello"});

    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{"hello"});
}

// README: type is not looked at when overwriting; a string value can be replaced with an int
TEST(Store, SetOverwritesAndCanChangeType)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"abc"});
    store.set(Value{1}, Value{1});

    EXPECT_EQ(store.get(Value{1}), Value_or_null{1});
}

// README design decision: keys are typed, so :1 and $1 are different keys
TEST(Store, IntKeyNotFoundByStringKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"int key"});

    EXPECT_EQ(store.get(Value{"1"}), Value_or_null{std::monostate{}});
}

// setting $1 must not overwrite :1
TEST(Store, StringKeyDoesNotOverwriteIntKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"int key"});
    store.set(Value{"1"}, Value{"string key"});

    EXPECT_EQ(store.get(Value{1}), Value_or_null{"int key"});
}

TEST(Store, DelExistingKeyReturnsTrueAndRemovesIt)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});

    EXPECT_TRUE(store.del(Value{"a"}));
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{std::monostate{}});
}

TEST(Store, DelMissingKeyReturnsFalse)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_FALSE(store.del(Value{"a"}));
}

// deleting $1 must not remove :1
TEST(Store, DelStringKeyLeavesIntKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"int key"});
    store.set(Value{"1"}, Value{"string key"});

    EXPECT_TRUE(store.del(Value{"1"}));
    EXPECT_EQ(store.get(Value{1}), Value_or_null{"int key"});
}

TEST(Store, ExistsAfterSet)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});

    EXPECT_TRUE(store.exists(Value{"a"}));
}

TEST(Store, ExistsMissingKey)
{
    const Temp_aof aof{};
    const Store store{aof.path()};

    EXPECT_FALSE(store.exists(Value{"a"}));
}

TEST(Store, ExistsAfterDel)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});
    store.del(Value{"a"});

    EXPECT_FALSE(store.exists(Value{"a"}));
}

TEST(Store, ExistsIntKeyNotFoundByStringKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"int key"});

    EXPECT_FALSE(store.exists(Value{"1"}));
}

TEST(Store, TypeMissingKeyIsNone)
{
    const Temp_aof aof{};
    const Store store{aof.path()};

    EXPECT_EQ(store.type(Value{"a"}), Value_util::Value_type::none);
}

TEST(Store, TypeIntValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(store.type(Value{"a"}), Value_util::Value_type::int64);
}

// "5" is still a string; TYPE reports the stored type, not whether the text looks numeric
TEST(Store, TypeNumericLookingStringIsString)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"5"});

    EXPECT_EQ(store.type(Value{"a"}), Value_util::Value_type::string);
}

// TYPE is about the value, so it follows an overwrite that changes the value's type
TEST(Store, TypeFollowsOverwrite)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"abc"});
    store.set(Value{"a"}, Value{1});

    EXPECT_EQ(store.type(Value{"a"}), Value_util::Value_type::int64);
}

TEST(Store, TypeAfterDelIsNone)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});
    store.del(Value{"a"});

    EXPECT_EQ(store.type(Value{"a"}), Value_util::Value_type::none);
}

// keys are typed, so $1 misses :1; and TYPE reports the stored value's type, not the key's ($ vs :)
TEST(Store, TypeIntKeyNotFoundByStringKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{1}, Value{"int key"});

    EXPECT_EQ(store.type(Value{1}), Value_util::Value_type::string);
    EXPECT_EQ(store.type(Value{"1"}), Value_util::Value_type::none);
}

// a missing key counts as 0, so INCR creates it with 1
TEST(Store, IncrMissingKeyCreatesOne)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(store.incr(Value{"a"}), 1);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{int64_t{1}});
}

TEST(Store, IncrExistingIntStoresNewValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(store.incr(Value{"a"}), 6);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{int64_t{6}});
}

// values are typed: $5 is a string, not a number
TEST(Store, IncrStringValueThrowsAndLeavesValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"5"});

    EXPECT_ERROR(store.incr(Value{"a"}), Error_code::store_value_not_integer);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{"5"});
}

TEST(Store, IncrMaxThrowsAndLeavesValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{std::numeric_limits<int64_t>::max()});

    EXPECT_ERROR(store.incr(Value{"a"}), Error_code::value_out_of_range);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{std::numeric_limits<int64_t>::max()});
}

// incrementing :1 must not create or change $1
TEST(Store, IncrIntKeyLeavesStringKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"1"}, Value{10});

    EXPECT_EQ(store.incr(Value{1}), 1);
    EXPECT_EQ(store.get(Value{"1"}), Value_or_null{int64_t{10}});
}

// a missing key counts as 0, so DECR creates it with -1
TEST(Store, DecrMissingKeyCreatesMinusOne)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(store.decr(Value{"a"}), -1);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{int64_t{-1}});
}

TEST(Store, DecrExistingIntStoresNewValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(store.decr(Value{"a"}), 4);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{int64_t{4}});
}

TEST(Store, DecrStringValueThrowsAndLeavesValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"5"});

    EXPECT_ERROR(store.decr(Value{"a"}), Error_code::store_value_not_integer);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{"5"});
}

TEST(Store, DecrMinThrowsAndLeavesValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{std::numeric_limits<int64_t>::min()});

    EXPECT_ERROR(store.decr(Value{"a"}), Error_code::value_out_of_range);
    EXPECT_EQ(store.get(Value{"a"}), Value_or_null{std::numeric_limits<int64_t>::min()});
}
