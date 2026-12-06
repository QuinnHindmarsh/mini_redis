#include "../src/store/execute.h" // Executor::execute
#include "../src/store/store.h"   // Store
#include "../src/types/command.h" // Command
#include "../src/types/error.h"   // Error_code
#include "../src/types/keyword.h" // Keyword
#include "../src/types/value.h"   // Value, Value_or_null
#include "expect_error.h"         // EXPECT_ERROR
#include "temp_aof.h"             // Temp_aof

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_FALSE

// Commands are built by hand so these tests only exercise the executor (and the store under it).
// pipeline_test.cpp checks lexer -> parser -> executor together.

// ---------- PING ----------

TEST(ExecutorPing, RepliesPong)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    const Command cmd{Keyword::ping, {}};

    EXPECT_EQ(Executor::execute(cmd, store), "+PONG");
}

// ---------- SET ----------

TEST(ExecutorSet, RepliesOk)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    const Command cmd{Keyword::set, {Value{"a"}, Value{1}}};

    EXPECT_EQ(Executor::execute(cmd, store), "+OK");
}

// SET $value $key: if the executor swapped args[0] and args[1], $key would be the key instead
TEST(ExecutorSet, UsesArgsInOrder)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    const Command cmd{Keyword::set, {Value{"value"}, Value{"key"}}};
    Executor::execute(cmd, store);

    EXPECT_EQ(store.get(Value{"value"}), Value_or_null{"key"});
}

// ---------- GET: the exact text the client receives ----------

TEST(ExecutorGet, IntValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), ":5");
}

TEST(ExecutorGet, NegativeIntValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{-5});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), ":-5");
}

TEST(ExecutorGet, StringValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"hello"});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), "$hello");
}

TEST(ExecutorGet, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), "_");
}

// ---------- DEL ----------

TEST(ExecutorDel, ExistingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});

    EXPECT_EQ(Executor::execute(Command{Keyword::del, {Value{"a"}}}, store), ":1");
}

TEST(ExecutorDel, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::del, {Value{"a"}}}, store), ":0");
}

// ---------- EXISTS ----------

TEST(ExecutorExists, ExistingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{1});

    EXPECT_EQ(Executor::execute(Command{Keyword::exists, {Value{"a"}}}, store), ":1");
}

TEST(ExecutorExists, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::exists, {Value{"a"}}}, store), ":0");
}

// ---------- TYPE ----------

TEST(ExecutorType, IntValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(Executor::execute(Command{Keyword::type, {Value{"a"}}}, store), "+int");
}

TEST(ExecutorType, StringValue)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"hello"});

    EXPECT_EQ(Executor::execute(Command{Keyword::type, {Value{"a"}}}, store), "+string");
}

TEST(ExecutorType, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::type, {Value{"a"}}}, store), "_");
}

// TYPE only reads: it must not create the key the way INCR/DECR do
TEST(ExecutorType, MissingKeyNotCreated)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    Executor::execute(Command{Keyword::type, {Value{"a"}}}, store);

    EXPECT_FALSE(store.exists(Value{"a"}));
}

// ---------- INCR ----------

TEST(ExecutorIncr, ExistingInt)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{2});

    EXPECT_EQ(Executor::execute(Command{Keyword::incr, {Value{"a"}}}, store), ":3");
}

TEST(ExecutorIncr, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::incr, {Value{"a"}}}, store), ":1");
}

// the store's error is not caught by the executor; handle_client turns it into the -ERR reply
TEST(ExecutorIncr, StringValueThrows)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{"4"});

    EXPECT_ERROR(Executor::execute(Command{Keyword::incr, {Value{"a"}}}, store), Error_code::store_value_not_integer);
}

// ---------- DECR ----------

TEST(ExecutorDecr, ExistingInt)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    store.set(Value{"a"}, Value{3});

    EXPECT_EQ(Executor::execute(Command{Keyword::decr, {Value{"a"}}}, store), ":2");
}

TEST(ExecutorDecr, MissingKey)
{
    const Temp_aof aof{};
    Store store{aof.path()};

    EXPECT_EQ(Executor::execute(Command{Keyword::decr, {Value{"a"}}}, store), ":-1");
}

// ---------- errors ----------

// num_keywords is not a real keyword; the executor must refuse it rather than fall through silently.
// A new keyword missing from the executor's switch is caught at compile time by -Wswitch;
// this throw is the runtime backstop for num_keywords (or any out-of-range Keyword value).
TEST(ExecutorErrors, UnimplementedKeywordThrows)
{
    const Temp_aof aof{};
    Store store{aof.path()};
    const Command cmd{Keyword::num_keywords, {}};

    EXPECT_ERROR(Executor::execute(cmd, store), Error_code::executor_not_implemented);
}
