#include "../src/protocol/lexer.h"  // Lexer::tokenise
#include "../src/protocol/parser.h" // Parser::parse
#include "../src/store/execute.h"   // Executor::execute
#include "../src/store/store.h"     // Store
#include "../src/types/error.h"     // Error_code
#include "expect_error.h"           // EXPECT_ERROR

#include <gtest/gtest.h> // TEST_F, ASSERT_EQ, EXPECT_EQ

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
        Store m_store{};

        std::string run(std::string_view line)
        {
            return Executor::execute(Parser::parse(Lexer::tokenise(line)), m_store);
        }

        void SetUp() override
        {
            ASSERT_EQ(run("SET :1 $abc"), "+OK");
            ASSERT_EQ(run("SET :1 :1"), "+OK");
            ASSERT_EQ(run("SET $a $2"), "+OK");
            ASSERT_EQ(run(R"(SET $"multiple words" :3)"), "+OK");
        }
    };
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

// README: set("$a", ":abc") -> -ERR. The error is thrown before the executor runs, so $a keeps its value.
TEST_F(PipelineReadme, FailedSetLeavesValueUnchanged)
{
    EXPECT_ERROR(run("SET $a :abc"), Error_code::lexer_malformed_integer);

    EXPECT_EQ(run("GET $a"), "$2");
}
