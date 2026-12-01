#include "../src/protocol/lexer.h"  // Lexer::tokenise
#include "../src/protocol/parser.h" // Parser::parse
#include "../src/types/command.h"   // Command
#include "../src/types/keyword.h"   // Keyword
#include "../src/types/token.h"     // Token
#include "../src/types/value.h"     // Value

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_THROW

#include <vector>

// Tokens are built by hand so these tests only exercise the parser.
// The ParserFromLexer suite at the bottom checks the two stages together.

// ---------- valid GET ----------

TEST(ParserGet, StringKey)
{
    const std::vector<Token> tokens{Keyword::get, Value{"abc"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::get);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"abc"}}));
}

TEST(ParserGet, IntKey)
{
    const std::vector<Token> tokens{Keyword::get, Value{1}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::get);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{1}}));
}

// ---------- valid SET, every key/value type combination ----------

TEST(ParserSet, StringKeyStringValue)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Value{"b"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"a"}, Value{"b"}}));
}

TEST(ParserSet, StringKeyIntValue)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Value{1}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"a"}, Value{1}}));
}

TEST(ParserSet, IntKeyStringValue)
{
    const std::vector<Token> tokens{Keyword::set, Value{1}, Value{"b"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{1}, Value{"b"}}));
}

TEST(ParserSet, IntKeyIntValue)
{
    const std::vector<Token> tokens{Keyword::set, Value{1}, Value{2}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{1}, Value{2}}));
}

// args must stay in the order they were given: args[0] is the key, args[1] the value
TEST(ParserSet, KeepsArgOrder)
{
    const std::vector<Token> tokens{Keyword::set, Value{"value"}, Value{"key"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"value"}, Value{"key"}}));
}

// $1 and :1 are different keys, so the parser must not merge their types
TEST(ParserSet, SameTextDifferentTypes)
{
    const std::vector<Token> tokens{Keyword::set, Value{"1"}, Value{1}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"1"}, Value{1}}));
}

// ---------- wrong number of args ----------

// TODO: update when the parser's error type changes
TEST(ParserArgCount, GetNoArgs)
{
    const std::vector<Token> tokens{Keyword::get};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserArgCount, GetTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::get, Value{"a"}, Value{"b"}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserArgCount, SetNoArgs)
{
    const std::vector<Token> tokens{Keyword::set};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserArgCount, SetOneArg)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserArgCount, SetTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Value{1}, Value{2}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// ---------- no keyword ----------

TEST(ParserNoKeyword, Empty)
{
    const std::vector<Token> tokens{};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserNoKeyword, SingleValue)
{
    const std::vector<Token> tokens{Value{"a"}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// right count for SET's args, but there is nothing to say which command it is
TEST(ParserNoKeyword, AllValues)
{
    const std::vector<Token> tokens{Value{"a"}, Value{1}, Value{"b"}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// ---------- multiple keywords ----------

TEST(ParserMultipleKeywords, KeywordsOnly)
{
    const std::vector<Token> tokens{Keyword::get, Keyword::set};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// the arg count is right for GET, so only the structure check can catch this
TEST(ParserMultipleKeywords, KeywordInArgPosition)
{
    const std::vector<Token> tokens{Keyword::get, Keyword::get};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserMultipleKeywords, KeywordAfterValidGet)
{
    const std::vector<Token> tokens{Keyword::get, Value{"a"}, Keyword::set};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

TEST(ParserMultipleKeywords, KeywordBetweenSetArgs)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Keyword::get, Value{1}};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// keyword last, with SET's arg count correct if it were counted as an arg
TEST(ParserMultipleKeywords, KeywordAsLastSetArg)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Keyword::get};
    EXPECT_THROW(Parser::parse(tokens), const char *);
}

// ---------- lexer + parser together ----------

TEST(ParserFromLexer, Get)
{
    const Command cmd{Parser::parse(Lexer::tokenise("get $abc"))};

    EXPECT_EQ(cmd.keyword, Keyword::get);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"abc"}}));
}

TEST(ParserFromLexer, SetQuotedKey)
{
    const Command cmd{Parser::parse(Lexer::tokenise(R"(SET $"multiple words" :3)"))};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"multiple words"}, Value{3}}));
}

// README whitespace example
TEST(ParserFromLexer, SetMixedWhitespace)
{
    const Command cmd{Parser::parse(Lexer::tokenise("SET \t \n \r :5      :6"))};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{5}, Value{6}}));
}

// no whitespace after the closing quote
TEST(ParserFromLexer, SetQuotedKeyNoSpace)
{
    const Command cmd{Parser::parse(Lexer::tokenise(R"(SET $"a b":1)"))};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"a b"}, Value{1}}));
}

// README: keywords can be used as values ($set, $"get"), and values keep their case
TEST(ParserFromLexer, KeywordsAsValues)
{
    const Command cmd{Parser::parse(Lexer::tokenise(R"(SET $SET $"get")"))};

    EXPECT_EQ(cmd.keyword, Keyword::set);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"SET"}, Value{"get"}}));
}

// ---------- parser errors from the README ----------

// README: no tokens in input -> parser error
TEST(ParserFromLexer, EmptyInput)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("")), const char *);
}

TEST(ParserFromLexer, WhitespaceOnlyInput)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise(" \t\r\n ")), const char *);
}

// README: wrong amount of arguments -> parser error
TEST(ParserFromLexer, GetTooManyArgs)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("Get $abc $Def")), const char *);
}

TEST(ParserFromLexer, GetNoArgs)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("Get")), const char *);
}

TEST(ParserFromLexer, SetOneArg)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("Set :10")), const char *);
}

// README example: set("$3") -> -ERR
TEST(ParserFromLexer, SetMissingValue)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("SET $3")), const char *);
}

// README example: get("$a", ":abc") -> -ERR, with :1 so the input is valid for the lexer
TEST(ParserFromLexer, GetExtraArg)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("GET $a :1")), const char *);
}

// README: multiple keywords -> parser error
TEST(ParserFromLexer, MultipleKeywords)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise("Get Set :10 :11 :12")), const char *);
}

// README: $"abc"get -> abc, KEYWORD_GET, so the GET here is a second keyword, not an arg
TEST(ParserFromLexer, KeywordStraightAfterQuote)
{
    EXPECT_THROW(Parser::parse(Lexer::tokenise(R"(SET $"a"GET $b)")), const char *);
}
