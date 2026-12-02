#include "../src/protocol/lexer.h"  // Lexer::tokenise
#include "../src/protocol/parser.h" // Parser::parse
#include "../src/types/command.h"   // Command
#include "../src/types/error.h"     // Error_code
#include "../src/types/keyword.h"   // Keyword
#include "../src/types/token.h"     // Token
#include "../src/types/value.h"     // Value
#include "expect_error.h"           // EXPECT_ERROR

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_TRUE

#include <vector>

// Tokens are built by hand so these tests only exercise the parser.
// The ParserFromLexer suite at the bottom checks the two stages together.

// ---------- valid PING ----------

TEST(ParserPing, NoArgs)
{
    const std::vector<Token> tokens{Keyword::ping};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::ping);
    EXPECT_TRUE(cmd.args.empty());
}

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

// ---------- valid DEL ----------

TEST(ParserDel, StringKey)
{
    const std::vector<Token> tokens{Keyword::del, Value{"abc"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::del);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"abc"}}));
}

// ---------- valid EXISTS ----------

TEST(ParserExists, IntKey)
{
    const std::vector<Token> tokens{Keyword::exists, Value{1}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::exists);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{1}}));
}

// ---------- valid TYPE ----------

TEST(ParserType, StringKey)
{
    const std::vector<Token> tokens{Keyword::type, Value{"a"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::type);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"a"}}));
}

// ---------- valid INCR ----------

TEST(ParserIncr, IntKey)
{
    const std::vector<Token> tokens{Keyword::incr, Value{2}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::incr);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{2}}));
}

// ---------- valid DECR ----------

TEST(ParserDecr, StringKey)
{
    const std::vector<Token> tokens{Keyword::decr, Value{"a"}};
    const Command cmd{Parser::parse(tokens)};

    EXPECT_EQ(cmd.keyword, Keyword::decr);
    EXPECT_EQ(cmd.args, (std::vector<Value>{Value{"a"}}));
}

// ---------- wrong number of args ----------

TEST(ParserArgCount, PingOneArg)
{
    const std::vector<Token> tokens{Keyword::ping, Value{"a"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, GetNoArgs)
{
    const std::vector<Token> tokens{Keyword::get};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, GetTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::get, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, SetNoArgs)
{
    const std::vector<Token> tokens{Keyword::set};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, SetOneArg)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, SetTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Value{1}, Value{2}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, DelNoArgs)
{
    const std::vector<Token> tokens{Keyword::del};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, DelTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::del, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, ExistsNoArgs)
{
    const std::vector<Token> tokens{Keyword::exists};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, ExistsTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::exists, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, TypeNoArgs)
{
    const std::vector<Token> tokens{Keyword::type};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, TypeTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::type, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, IncrNoArgs)
{
    const std::vector<Token> tokens{Keyword::incr};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, IncrTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::incr, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, DecrNoArgs)
{
    const std::vector<Token> tokens{Keyword::decr};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

TEST(ParserArgCount, DecrTooManyArgs)
{
    const std::vector<Token> tokens{Keyword::decr, Value{"a"}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_wrong_arg_count);
}

// ---------- no keyword ----------

TEST(ParserNoKeyword, Empty)
{
    const std::vector<Token> tokens{};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_empty_command);
}

TEST(ParserNoKeyword, SingleValue)
{
    const std::vector<Token> tokens{Value{"a"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_missing_keyword);
}

// right count for SET's args, but there is nothing to say which command it is
TEST(ParserNoKeyword, AllValues)
{
    const std::vector<Token> tokens{Value{"a"}, Value{1}, Value{"b"}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_missing_keyword);
}

// ---------- multiple keywords ----------

TEST(ParserMultipleKeywords, KeywordsOnly)
{
    const std::vector<Token> tokens{Keyword::get, Keyword::set};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_unexpected_keyword);
}

// the arg count is right for GET, so only the structure check can catch this
TEST(ParserMultipleKeywords, KeywordInArgPosition)
{
    const std::vector<Token> tokens{Keyword::get, Keyword::get};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_unexpected_keyword);
}

TEST(ParserMultipleKeywords, KeywordAfterValidGet)
{
    const std::vector<Token> tokens{Keyword::get, Value{"a"}, Keyword::set};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_unexpected_keyword);
}

TEST(ParserMultipleKeywords, KeywordBetweenSetArgs)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Keyword::get, Value{1}};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_unexpected_keyword);
}

// keyword last, with SET's arg count correct if it were counted as an arg
TEST(ParserMultipleKeywords, KeywordAsLastSetArg)
{
    const std::vector<Token> tokens{Keyword::set, Value{"a"}, Keyword::get};
    EXPECT_ERROR(Parser::parse(tokens), Error_code::parser_unexpected_keyword);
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
    const Command cmd{Parser::parse(Lexer::tokenise("SET \t \r :5      :6"))};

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
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("")), Error_code::parser_empty_command);
}

TEST(ParserFromLexer, WhitespaceOnlyInput)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise(" \t\r ")), Error_code::parser_empty_command);
}

// README: wrong amount of arguments -> parser error
TEST(ParserFromLexer, GetTooManyArgs)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("Get $abc $Def")), Error_code::parser_wrong_arg_count);
}

TEST(ParserFromLexer, GetNoArgs)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("Get")), Error_code::parser_wrong_arg_count);
}

TEST(ParserFromLexer, SetOneArg)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("Set :10")), Error_code::parser_wrong_arg_count);
}

// README example: set("$3") -> -ERR
TEST(ParserFromLexer, SetMissingValue)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("SET $3")), Error_code::parser_wrong_arg_count);
}

// README example: get("$a", ":abc") -> -ERR, with :1 so the input is valid for the lexer
TEST(ParserFromLexer, GetExtraArg)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("GET $a :1")), Error_code::parser_wrong_arg_count);
}

// README: multiple keywords -> parser error
TEST(ParserFromLexer, MultipleKeywords)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise("Get Set :10 :11 :12")), Error_code::parser_unexpected_keyword);
}

// README: $"abc"get -> abc, KEYWORD_GET, so the GET here is a second keyword, not an arg
TEST(ParserFromLexer, KeywordStraightAfterQuote)
{
    EXPECT_ERROR(Parser::parse(Lexer::tokenise(R"(SET $"a"GET $b)")), Error_code::parser_unexpected_keyword);
}
