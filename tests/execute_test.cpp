#include "../src/store/execute.h" // Executor::execute
#include "../src/store/store.h"   // Store
#include "../src/types/command.h" // Command
#include "../src/types/error.h"   // Error_code
#include "../src/types/keyword.h" // Keyword
#include "../src/types/value.h"   // Value, Value_or_null
#include "expect_error.h"         // EXPECT_ERROR

#include <gtest/gtest.h> // TEST, EXPECT_EQ

// Commands are built by hand so these tests only exercise the executor (and the store under it).
// pipeline_test.cpp checks lexer -> parser -> executor together.

// ---------- SET ----------

TEST(ExecutorSet, RepliesOk)
{
    Store store{};
    const Command cmd{Keyword::set, {Value{"a"}, Value{1}}};

    EXPECT_EQ(Executor::execute(cmd, store), "+OK");
}

// SET $value $key: if the executor swapped args[0] and args[1], $key would be the key instead
TEST(ExecutorSet, UsesArgsInOrder)
{
    Store store{};
    const Command cmd{Keyword::set, {Value{"value"}, Value{"key"}}};
    Executor::execute(cmd, store);

    EXPECT_EQ(store.get(Value{"value"}), Value_or_null{"key"});
}

// ---------- GET: the exact text the client receives ----------

TEST(ExecutorGet, IntValue)
{
    Store store{};
    store.set(Value{"a"}, Value{5});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), ":5");
}

TEST(ExecutorGet, NegativeIntValue)
{
    Store store{};
    store.set(Value{"a"}, Value{-5});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), ":-5");
}

TEST(ExecutorGet, StringValue)
{
    Store store{};
    store.set(Value{"a"}, Value{"hello"});

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), "$hello");
}

TEST(ExecutorGet, MissingKey)
{
    Store store{};

    EXPECT_EQ(Executor::execute(Command{Keyword::get, {Value{"a"}}}, store), "_");
}

// ---------- errors ----------

// num_keywords is not a real keyword; the executor must refuse it rather than fall through silently.
// This is the guard that fires if a new keyword is added but not to the executor.
TEST(ExecutorErrors, UnimplementedKeywordThrows)
{
    Store store{};
    const Command cmd{Keyword::num_keywords, {}};

    EXPECT_ERROR(Executor::execute(cmd, store), Error_code::executor_not_implemented);
}
