#include "../src/protocol/lexer.h"  // Lexer::tokenise
#include "../src/protocol/parser.h" // Parser::parse
#include "../src/store/execute.h"   // Executor::execute
#include "../src/store/store.h"     // Store
#include "../src/types/error.h"     // Error_code
#include "expect_error.h"           // EXPECT_ERROR
#include "temp_aof.h"               // Temp_aof

#include <gtest/gtest.h> // testing::Test, TEST_F, ASSERT_EQ, EXPECT_EQ

#include <string>
#include <string_view>

// Lexer -> parser -> executor on one shared store, the same path handle_client takes for each line,
// but with no sockets. Errors from a single stage are covered in lexer_test.cpp and parser_test.cpp.

namespace
{
    // Every test starts from the store the README "Example use" SETs build.
    class PipelineReadme : public testing::Test
    {
    protected:
        Temp_aof m_aof{}; // declared before m_store, so the file outlives the store writing to it
        Store m_store{m_aof.path()};

        std::string run(std::string_view line)
        {
            return Executor::execute(Parser::parse(Lexer::tokenise(line)), m_store);
        }
        // Runs automatically before each test on a fresh Store. Every test starts from this state,
        // and changes one test makes are not seen by any other test.
        void SetUp() override
        {
            ASSERT_EQ(run("SET :1 $abc"), "+OK");
            ASSERT_EQ(run("SET :1 :1"), "+OK");
            ASSERT_EQ(run("SET $a $2"), "+OK");
            ASSERT_EQ(run(R"(SET $"multiple words" :3)"), "+OK");
        }
    };
}

// README: ping() -> +PONG
TEST_F(PipelineReadme, Ping)
{
    EXPECT_EQ(run("PING"), "+PONG");
}

TEST_F(PipelineReadme, PingLowercaseKeyword)
{
    EXPECT_EQ(run("ping"), "+PONG");
}

// :1 was set twice; the second SET wins
TEST_F(PipelineReadme, GetOverwrittenIntKey)
{
    EXPECT_EQ(run("GET :1"), ":1");
}

// keywords are case insensitive all the way through, not just in the lexer
TEST_F(PipelineReadme, GetLowercaseKeyword)
{
    EXPECT_EQ(run("get $a"), "$2");
}

TEST_F(PipelineReadme, GetMissingKey)
{
    EXPECT_EQ(run("GET $abc"), "_");
}

// the quotes are stripped by the lexer, so the stored key is the two words alone
TEST_F(PipelineReadme, GetQuotedKey)
{
    EXPECT_EQ(run(R"(GET $"multiple words")"), ":3");
}

// README: del("$ABC") -> :0, $ABC was never set
TEST_F(PipelineReadme, DelMissingKey)
{
    EXPECT_EQ(run("DEL $ABC"), ":0");
}

// README: del("$a") -> :1
TEST_F(PipelineReadme, DelExistingKey)
{
    EXPECT_EQ(run("DEL $a"), ":1");

    EXPECT_EQ(run("GET $a"), "_");
}

// README: exists("$a") -> :0. Each test starts from the fixture's SETs, so the DEL is replayed first
TEST_F(PipelineReadme, ExistsDeletedKey)
{
    ASSERT_EQ(run("DEL $a"), ":1");

    EXPECT_EQ(run("EXISTS $a"), ":0");
}

// README: exists(":1") -> :1
TEST_F(PipelineReadme, ExistsIntKey)
{
    EXPECT_EQ(run("EXISTS :1"), ":1");
}

// README: type(":1") -> +int
TEST_F(PipelineReadme, TypeIntValue)
{
    EXPECT_EQ(run("TYPE :1"), "+int");
}

// README: type("$a") -> _. $a was deleted earlier in the README, so the DEL is replayed first
TEST_F(PipelineReadme, TypeDeletedKey)
{
    ASSERT_EQ(run("DEL $a"), ":1");

    EXPECT_EQ(run("TYPE $a"), "_");
}

// without the README's DEL, $a holds the string "2"
TEST_F(PipelineReadme, TypeStringValue)
{
    EXPECT_EQ(run("TYPE $a"), "+string");
}

// README: type("$\"multiple words\"") has no expected reply written; the value is :3, so +int
TEST_F(PipelineReadme, TypeQuotedKey)
{
    EXPECT_EQ(run(R"(TYPE $"multiple words")"), "+int");
}

TEST_F(PipelineReadme, TypeMissingKey)
{
    EXPECT_EQ(run("TYPE $abc"), "_");
}

TEST_F(PipelineReadme, TypeLowercaseKeyword)
{
    EXPECT_EQ(run("type :1"), "+int");
}

// README: set(":2", ":2") -> +OK, incr(":2") -> :3
TEST_F(PipelineReadme, IncrExistingInt)
{
    EXPECT_EQ(run("SET :2 :2"), "+OK");

    EXPECT_EQ(run("INCR :2"), ":3");
}

// README: incr(":3") -> :1, :3 was never set
TEST_F(PipelineReadme, IncrMissingKey)
{
    EXPECT_EQ(run("INCR :3"), ":1");
}

// README: set(":4", "$4") -> +OK, incr(":4") -> -ERR. $4 is a string, so the value is left unchanged.
TEST_F(PipelineReadme, IncrStringValue)
{
    EXPECT_EQ(run("SET :4 $4"), "+OK");

    EXPECT_ERROR(run("INCR :4"), Error_code::store_value_not_integer);
    EXPECT_EQ(run("GET :4"), "$4");
}

// README: decr("$a") -> :-1. $a was deleted earlier in the README, so the DEL is replayed first
TEST_F(PipelineReadme, DecrDeletedKey)
{
    ASSERT_EQ(run("DEL $a"), ":1");

    EXPECT_EQ(run("DECR $a"), ":-1");
}

// without the README's DEL, $a still holds the string "2"
TEST_F(PipelineReadme, DecrStringValue)
{
    EXPECT_ERROR(run("DECR $a"), Error_code::store_value_not_integer);
    EXPECT_EQ(run("GET $a"), "$2");
}

// README: decr(":2") -> :2, after the SET and INCR above
TEST_F(PipelineReadme, DecrAfterIncr)
{
    ASSERT_EQ(run("SET :2 :2"), "+OK");
    ASSERT_EQ(run("INCR :2"), ":3");

    EXPECT_EQ(run("DECR :2"), ":2");
}

// INCR past the max is the same Value error the lexer throws for :9223372036854775808, and the value is kept
TEST_F(PipelineReadme, IncrOverflow)
{
    ASSERT_EQ(run("SET $max :9223372036854775807"), "+OK");

    EXPECT_ERROR(run("INCR $max"), Error_code::value_out_of_range);
    EXPECT_EQ(run("GET $max"), ":9223372036854775807");
}

TEST_F(PipelineReadme, DecrUnderflow)
{
    ASSERT_EQ(run("SET $min :-9223372036854775808"), "+OK");

    EXPECT_ERROR(run("DECR $min"), Error_code::value_out_of_range);
    EXPECT_EQ(run("GET $min"), ":-9223372036854775808");
}

// README: set("$a", ":abc") -> -ERR. The error is thrown before the executor runs, so $a keeps its value.
TEST_F(PipelineReadme, FailedSetLeavesValueUnchanged)
{
    EXPECT_ERROR(run("SET $a :abc"), Error_code::lexer_malformed_integer);

    EXPECT_EQ(run("GET $a"), "$2");
}
