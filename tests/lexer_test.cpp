#include "../src/protocol/lexer.h" // Lexer::tokenise
#include "../src/types/keyword.h"  // Keyword
#include "../src/types/token.h"    // Token
#include "../src/types/value.h"    // Value

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_THROW, EXPECT_TRUE

#include <cstdint> // int64_t
#include <limits>  // std::numeric_limits
#include <vector>


// TODO: update every EXPECT_THROW when i fix the type of error. Checking only the type means a
// throw test can pass for the wrong reason (any lexer error is a const char *).

// ---------- keywords ----------

TEST(LexerKeyword, GetUppercase)
{
    const std::vector<Token> expected{Keyword::get};
    EXPECT_EQ(Lexer::tokenise("GET"), expected);
}

TEST(LexerKeyword, GetLowercase)
{
    const std::vector<Token> expected{Keyword::get};
    EXPECT_EQ(Lexer::tokenise("get"), expected);
}

TEST(LexerKeyword, GetMixedCase)
{
    const std::vector<Token> expected{Keyword::get};
    EXPECT_EQ(Lexer::tokenise("geT"), expected);
}

TEST(LexerKeyword, GetLeadingAndTrailingSpace)
{
    const std::vector<Token> expected{Keyword::get};
    EXPECT_EQ(Lexer::tokenise("    GET    "), expected);
}

TEST(LexerKeyword, SetUppercase)
{
    const std::vector<Token> expected{Keyword::set};
    EXPECT_EQ(Lexer::tokenise("SET"), expected);
}

TEST(LexerKeyword, SetLowercase)
{
    const std::vector<Token> expected{Keyword::set};
    EXPECT_EQ(Lexer::tokenise("set"), expected);
}

TEST(LexerKeyword, SetMixedCase)
{
    const std::vector<Token> expected{Keyword::set};
    EXPECT_EQ(Lexer::tokenise("sEt"), expected);
}

TEST(LexerKeyword, SetLeadingAndTrailingSpace)
{
    const std::vector<Token> expected{Keyword::set};
    EXPECT_EQ(Lexer::tokenise("    SET    "), expected);
}

TEST(LexerKeyword, RejectsUnknownKeyword)
{
    EXPECT_THROW(Lexer::tokenise("GETS"), const char *);
}

// ---------- GET commands ----------

TEST(LexerGet, StringKey)
{
    const std::vector<Token> expected{Keyword::get, Value{"abc"}};
    EXPECT_EQ(Lexer::tokenise("GET $abc"), expected);
}

TEST(LexerGet, IntKey)
{
    const std::vector<Token> expected{Keyword::get, Value{123}};
    EXPECT_EQ(Lexer::tokenise("GET :123"), expected);
}

TEST(LexerGet, LeadingAndTrailingSpace)
{
    const std::vector<Token> expected{Keyword::get, Value{"abc"}};
    EXPECT_EQ(Lexer::tokenise("    GET    $abc    "), expected);
}

TEST(LexerGet, QuotedKey)
{
    const std::vector<Token> expected{Keyword::get, Value{"multiple words"}};
    EXPECT_EQ(Lexer::tokenise(R"(GET $"multiple words")"), expected);
}

// ---------- SET commands ----------

TEST(LexerSet, StringKeyIntValue)
{
    const std::vector<Token> expected{Keyword::set, Value{"abc"}, Value{123}};
    EXPECT_EQ(Lexer::tokenise("SET $abc :123"), expected);
}

TEST(LexerSet, IntKeyStringValue)
{
    const std::vector<Token> expected{Keyword::set, Value{1}, Value{"abc"}};
    EXPECT_EQ(Lexer::tokenise("SET :1 $abc"), expected);
}

TEST(LexerSet, StringKeyStringValue)
{
    const std::vector<Token> expected{Keyword::set, Value{"a"}, Value{"b"}};
    EXPECT_EQ(Lexer::tokenise("SET $a $b"), expected);
}

TEST(LexerSet, IntKeyIntValue)
{
    const std::vector<Token> expected{Keyword::set, Value{1}, Value{2}};
    EXPECT_EQ(Lexer::tokenise("SET :1 :2"), expected);
}

TEST(LexerSet, QuotedKey)
{
    const std::vector<Token> expected{Keyword::set, Value{"multiple words"}, Value{3}};
    EXPECT_EQ(Lexer::tokenise(R"(SET $"multiple words" :3)"), expected);
}

TEST(LexerSet, QuotedKeyAndValue)
{
    const std::vector<Token> expected{Keyword::set, Value{"a b"}, Value{"c d"}};
    EXPECT_EQ(Lexer::tokenise(R"(SET $"a b" $"c d")"), expected);
}

TEST(LexerSet, Lowercase)
{
    const std::vector<Token> expected{Keyword::set, Value{"abc"}, Value{1}};
    EXPECT_EQ(Lexer::tokenise("set $abc :1"), expected);
}

// ---------- strings ----------

TEST(LexerString, LeadingAndTrailingSpace)
{
    const std::vector<Token> expected{Value{"abc"}};
    EXPECT_EQ(Lexer::tokenise("                    $abc  "), expected);
}

TEST(LexerString, QuotedWithTrailingSpace)
{
    const std::vector<Token> expected{Value{"abc def "}};
    EXPECT_EQ(Lexer::tokenise(R"($"abc def ")"), expected);
}

TEST(LexerString, QuotedWithoutTrailingSpace)
{
    const std::vector<Token> expected{Value{"abc def"}};
    EXPECT_EQ(Lexer::tokenise(R"($"abc def")"), expected);
}

TEST(LexerString, KeepsCapitals)
{
    const std::vector<Token> expected{Value{"ABcDef"}};
    EXPECT_EQ(Lexer::tokenise("$ABcDef"), expected);
}

TEST(LexerString, EscapedQuote)
{
    const std::vector<Token> expected{Value{R"(a"b)"}};
    EXPECT_EQ(Lexer::tokenise(R"($"a\"b")"), expected);
}

TEST(LexerString, EscapedBackslash)
{
    const std::vector<Token> expected{Value{R"(a\b)"}};
    EXPECT_EQ(Lexer::tokenise(R"($"a\\b")"), expected);
}

// nc and telnet end lines with \r\n
TEST(LexerString, CrlfLineEnding)
{
    const std::vector<Token> expected{Keyword::get, Value{"abc"}};
    EXPECT_EQ(Lexer::tokenise("GET $abc\r\n"), expected);
}

// ---------- keywords passed as strings ----------

TEST(LexerKeywordAsString, Lowercase)
{
    const std::vector<Token> expected{Value{"get"}};
    EXPECT_EQ(Lexer::tokenise("$get"), expected);
}

TEST(LexerKeywordAsString, UppercaseKeepsCase)
{
    const std::vector<Token> expected{Value{"GET"}};
    EXPECT_EQ(Lexer::tokenise("$GET"), expected);
}

TEST(LexerKeywordAsString, AsKeyOfGet)
{
    const std::vector<Token> expected{Keyword::get, Value{"get"}};
    EXPECT_EQ(Lexer::tokenise("GET $get"), expected);
}

TEST(LexerKeywordAsString, Quoted)
{
    const std::vector<Token> expected{Value{"set"}};
    EXPECT_EQ(Lexer::tokenise(R"($"set")"), expected);
}

// ---------- strings containing numbers ----------

TEST(LexerStringWithNumbers, AllDigits)
{
    const std::vector<Token> expected{Value{"123"}};
    EXPECT_EQ(Lexer::tokenise("$123"), expected);
}

TEST(LexerStringWithNumbers, LettersThenDigits)
{
    const std::vector<Token> expected{Value{"abc123"}};
    EXPECT_EQ(Lexer::tokenise("$abc123"), expected);
}

TEST(LexerStringWithNumbers, DigitsAndLettersMixed)
{
    const std::vector<Token> expected{Value{"1a2b"}};
    EXPECT_EQ(Lexer::tokenise("$1a2b"), expected);
}

TEST(LexerStringWithNumbers, NegativeSign)
{
    const std::vector<Token> expected{Value{"-1"}};
    EXPECT_EQ(Lexer::tokenise("$-1"), expected);
}

TEST(LexerStringWithNumbers, QuotedDigitsWithSpaces)
{
    const std::vector<Token> expected{Value{"1 2 3"}};
    EXPECT_EQ(Lexer::tokenise(R"($"1 2 3")"), expected);
}

// ---------- multiple values ----------

TEST(LexerMultipleValues, ValuesOnlyMixedWhitespace)
{
    const std::vector<Token> expected{Value{1}, Value{"a"}, Value{2}};
    EXPECT_EQ(Lexer::tokenise(":1\t$a   :2"), expected);
}

// too many args is the parser's job, so the lexer accepts it
TEST(LexerMultipleValues, TooManyArgsForGet)
{
    const std::vector<Token> expected{Keyword::get, Value{"a"}, Value{"b"}};
    EXPECT_EQ(Lexer::tokenise("GET $a $b"), expected);
}

TEST(LexerMultipleValues, TooManyArgsForSet)
{
    const std::vector<Token> expected{Keyword::set, Value{"a"}, Value{1}, Value{2}};
    EXPECT_EQ(Lexer::tokenise("SET $a :1 :2"), expected);
}

// ---------- non-numeric ints ----------

TEST(LexerNonNumericInt, LettersOnly)
{
    EXPECT_THROW(Lexer::tokenise(":abc"), const char *);
}

TEST(LexerNonNumericInt, TrailingLetter)
{
    EXPECT_THROW(Lexer::tokenise(":12b"), const char *);
}

TEST(LexerNonNumericInt, LetterInMiddle)
{
    EXPECT_THROW(Lexer::tokenise(":12b2"), const char *);
}

TEST(LexerNonNumericInt, LeadingLetter)
{
    EXPECT_THROW(Lexer::tokenise(":b124"), const char *);
}

TEST(LexerNonNumericInt, Decimal)
{
    EXPECT_THROW(Lexer::tokenise(":1.5"), const char *);
}

TEST(LexerNonNumericInt, Hex)
{
    EXPECT_THROW(Lexer::tokenise(":0x10"), const char *);
}

TEST(LexerNonNumericInt, Exponent)
{
    EXPECT_THROW(Lexer::tokenise(":1e3"), const char *);
}

TEST(LexerNonNumericInt, DoublePrefix)
{
    EXPECT_THROW(Lexer::tokenise("::1"), const char *);
}

TEST(LexerNonNumericInt, StringPrefixAfterIntPrefix)
{
    EXPECT_THROW(Lexer::tokenise(":$1"), const char *);
}

// ---------- prefix characters inside strings ----------

// keys are typed, so $:1 is the string ":1", not the int 1
TEST(LexerPrefixInString, IntPrefix)
{
    const std::vector<Token> expected{Value{":1"}};
    EXPECT_EQ(Lexer::tokenise("$:1"), expected);
}

TEST(LexerPrefixInString, StringPrefix)
{
    const std::vector<Token> expected{Value{"$abc"}};
    EXPECT_EQ(Lexer::tokenise("$$abc"), expected);
}

// README example
TEST(LexerPrefixInString, ReadmeIntPrefixThenLetter)
{
    const std::vector<Token> expected{Value{":a"}};
    EXPECT_EQ(Lexer::tokenise("$:a"), expected);
}

// README example
TEST(LexerPrefixInString, ReadmeStringPrefixThenLetter)
{
    const std::vector<Token> expected{Value{"$a"}};
    EXPECT_EQ(Lexer::tokenise("$$a"), expected);
}

TEST(LexerPrefixInString, QuotedIntPrefix)
{
    const std::vector<Token> expected{Value{":a"}};
    EXPECT_EQ(Lexer::tokenise(R"($":a")"), expected);
}

TEST(LexerPrefixInString, QuotedStringPrefix)
{
    const std::vector<Token> expected{Value{"$a"}};
    EXPECT_EQ(Lexer::tokenise(R"($"$a")"), expected);
}

// ---------- empty values (invalid) ----------

TEST(LexerEmptyValue, StringPrefixOnly)
{
    EXPECT_THROW(Lexer::tokenise("$"), const char *);
}

TEST(LexerEmptyValue, EmptyQuotedString)
{
    EXPECT_THROW(Lexer::tokenise(R"($"")"), const char *);
}

TEST(LexerEmptyValue, EmptyQuotedStringInsideSet)
{
    EXPECT_THROW(Lexer::tokenise(R"(SET $a $"")"), const char *);
}

TEST(LexerEmptyValue, IntPrefixOnly)
{
    EXPECT_THROW(Lexer::tokenise(":"), const char *);
}

TEST(LexerEmptyValue, IntPrefixOnlyInsideSet)
{
    EXPECT_THROW(Lexer::tokenise("SET $a :"), const char *);
}

// ':' and '1' are separate tokens, leaving an empty int
TEST(LexerEmptyValue, SpaceAfterIntPrefix)
{
    EXPECT_THROW(Lexer::tokenise(": 1"), const char *);
}

// ---------- negative numbers ----------

TEST(LexerNegative, MinusOne)
{
    const std::vector<Token> expected{Value{-1}};
    EXPECT_EQ(Lexer::tokenise(":-1"), expected);
}

TEST(LexerNegative, MultiDigit)
{
    const std::vector<Token> expected{Value{-123}};
    EXPECT_EQ(Lexer::tokenise(":-123"), expected);
}

TEST(LexerNegative, NegativeZeroIsZero)
{
    const std::vector<Token> expected{Value{0}};
    EXPECT_EQ(Lexer::tokenise(":-0"), expected);
}

TEST(LexerNegative, InsideSet)
{
    const std::vector<Token> expected{Keyword::set, Value{"a"}, Value{-5}};
    EXPECT_EQ(Lexer::tokenise("SET $a :-5"), expected);
}

TEST(LexerNegative, RejectsSignWithoutDigits)
{
    EXPECT_THROW(Lexer::tokenise(":-"), const char *);
}

TEST(LexerNegative, RejectsDoubleSign)
{
    EXPECT_THROW(Lexer::tokenise(":--1"), const char *);
}

TEST(LexerNegative, RejectsTrailingSign)
{
    EXPECT_THROW(Lexer::tokenise(":1-"), const char *);
}

// ---------- explicitly positive numbers ----------

TEST(LexerPositive, PlusOne)
{
    const std::vector<Token> expected{Value{1}};
    EXPECT_EQ(Lexer::tokenise(":+1"), expected);
}

TEST(LexerPositive, MultiDigit)
{
    const std::vector<Token> expected{Value{123}};
    EXPECT_EQ(Lexer::tokenise(":+123"), expected);
}

TEST(LexerPositive, PositiveZeroIsZero)
{
    const std::vector<Token> expected{Value{0}};
    EXPECT_EQ(Lexer::tokenise(":+0"), expected);
}

TEST(LexerPositive, RejectsSignWithoutDigits)
{
    EXPECT_THROW(Lexer::tokenise(":+"), const char *);
}

TEST(LexerPositive, RejectsDoubleSign)
{
    EXPECT_THROW(Lexer::tokenise(":++1"), const char *);
}

TEST(LexerPositive, RejectsPlusThenMinus)
{
    EXPECT_THROW(Lexer::tokenise(":+-1"), const char *);
}

TEST(LexerPositive, RejectsMinusThenPlus)
{
    EXPECT_THROW(Lexer::tokenise(":-+1"), const char *);
}

TEST(LexerPositive, RejectsTrailingSign)
{
    EXPECT_THROW(Lexer::tokenise(":1+"), const char *);
}

// ---------- overflow ----------

TEST(LexerOverflow, MaxFits)
{
    const std::vector<Token> expected{Value{std::numeric_limits<int64_t>::max()}};
    EXPECT_EQ(Lexer::tokenise(":9223372036854775807"), expected);
}

TEST(LexerOverflow, MaxWithPlusFits)
{
    const std::vector<Token> expected{Value{std::numeric_limits<int64_t>::max()}};
    EXPECT_EQ(Lexer::tokenise(":+9223372036854775807"), expected);
}

TEST(LexerOverflow, RejectsMaxPlusOne)
{
    EXPECT_THROW(Lexer::tokenise(":9223372036854775808"), const char *);
}

TEST(LexerOverflow, RejectsMaxPlusOneWithPlus)
{
    EXPECT_THROW(Lexer::tokenise(":+9223372036854775808"), const char *);
}

// fits in uint64_t but not int64_t
TEST(LexerOverflow, RejectsUint64Max)
{
    EXPECT_THROW(Lexer::tokenise(":18446744073709551615"), const char *);
}

TEST(LexerOverflow, RejectsFarTooLarge)
{
    EXPECT_THROW(Lexer::tokenise(":99999999999999999999999999"), const char *);
}

// ---------- underflow ----------

TEST(LexerUnderflow, MinFits)
{
    const std::vector<Token> expected{Value{std::numeric_limits<int64_t>::min()}};
    EXPECT_EQ(Lexer::tokenise(":-9223372036854775808"), expected);
}

TEST(LexerUnderflow, RejectsMinMinusOne)
{
    EXPECT_THROW(Lexer::tokenise(":-9223372036854775809"), const char *);
}

TEST(LexerUnderflow, RejectsFarTooSmall)
{
    EXPECT_THROW(Lexer::tokenise(":-99999999999999999999999999"), const char *);
}

// ---------- unterminated quotes ----------

TEST(LexerUnterminatedQuote, Word)
{
    EXPECT_THROW(Lexer::tokenise(R"($"abc)"), const char *);
}

TEST(LexerUnterminatedQuote, OpeningQuoteOnly)
{
    EXPECT_THROW(Lexer::tokenise(R"($")"), const char *);
}

TEST(LexerUnterminatedQuote, MultipleWords)
{
    EXPECT_THROW(Lexer::tokenise(R"($"abc def)"), const char *);
}

// the only closing quote is escaped, so it is part of the string
TEST(LexerUnterminatedQuote, EscapedClosingQuote)
{
    EXPECT_THROW(Lexer::tokenise(R"($"abc\")"), const char *);
}

// the quote swallows the rest of the line, including :1
TEST(LexerUnterminatedQuote, InsideSet)
{
    EXPECT_THROW(Lexer::tokenise(R"(SET $"abc :1)"), const char *);
}

// ---------- strings without a prefix ----------

TEST(LexerNoPrefix, Word)
{
    EXPECT_THROW(Lexer::tokenise("abc"), const char *);
}

TEST(LexerNoPrefix, Digits)
{
    EXPECT_THROW(Lexer::tokenise("123"), const char *);
}

TEST(LexerNoPrefix, KeyOfGet)
{
    EXPECT_THROW(Lexer::tokenise("GET abc"), const char *);
}

TEST(LexerNoPrefix, ValueOfSet)
{
    EXPECT_THROW(Lexer::tokenise("SET $abc def"), const char *);
}

TEST(LexerNoPrefix, Quoted)
{
    EXPECT_THROW(Lexer::tokenise(R"("abc def")"), const char *);
}

// ---------- empty input ----------

TEST(LexerEmpty, EmptyString)
{
    EXPECT_TRUE(Lexer::tokenise("").empty());
}

TEST(LexerEmpty, SpacesOnly)
{
    EXPECT_TRUE(Lexer::tokenise("     ").empty());
}

TEST(LexerEmpty, MixedWhitespaceOnly)
{
    EXPECT_TRUE(Lexer::tokenise(" \t\r\n ").empty());
}

// ---------- escapes inside quotes (README: Escape chars) ----------

TEST(LexerEscape, ReadmeExample)
{
    const std::vector<Token> expected{Value{R"("Hello World" - Me)"}};
    EXPECT_EQ(Lexer::tokenise(R"($"\"Hello World\" - Me")"), expected);
}

TEST(LexerEscape, OtherCharBecomesLiteral)
{
    const std::vector<Token> expected{Value{"a"}};
    EXPECT_EQ(Lexer::tokenise(R"($"\a")"), expected);
}

// \n is the letter n, not a newline
TEST(LexerEscape, BackslashNIsLetterN)
{
    const std::vector<Token> expected{Value{"anb"}};
    EXPECT_EQ(Lexer::tokenise(R"($"a\nb")"), expected);
}

TEST(LexerEscape, EscapedBackslashBeforeClosingQuote)
{
    const std::vector<Token> expected{Value{R"(abc\)"}};
    EXPECT_EQ(Lexer::tokenise(R"($"abc\\")"), expected);
}

// the backslash has nothing to escape and there is no closing quote
TEST(LexerEscape, TrailingBackslashIsUnterminated)
{
    EXPECT_THROW(Lexer::tokenise(R"($"abc\)"), const char *);
}

// the whole string is one escaped backslash
TEST(LexerEscape, OnlyEscapedBackslash)
{
    const std::vector<Token> expected{Value{R"(\)"}};
    EXPECT_EQ(Lexer::tokenise(R"($"\\")"), expected);
}

// the only quote after the opening one is escaped, so the string never closes
TEST(LexerEscape, OnlyEscapedQuoteIsUnterminated)
{
    EXPECT_THROW(Lexer::tokenise(R"($"\")"), const char *);
}

TEST(LexerEscape, EscapedDollar)
{
    const std::vector<Token> expected{Value{"$"}};
    EXPECT_EQ(Lexer::tokenise(R"($"\$")"), expected);
}

// ---------- every char is literal outside quotes (README: Escape chars) ----------

TEST(LexerLiteralOutsideQuotes, BackslashQuote)
{
    const std::vector<Token> expected{Value{R"(a\"b)"}};
    EXPECT_EQ(Lexer::tokenise(R"($a\"b)"), expected);
}

TEST(LexerLiteralOutsideQuotes, DoubleBackslash)
{
    const std::vector<Token> expected{Value{R"(a\\b)"}};
    EXPECT_EQ(Lexer::tokenise(R"($a\\b)"), expected);
}

TEST(LexerLiteralOutsideQuotes, OnlyDoubleBackslash)
{
    const std::vector<Token> expected{Value{R"(\\)"}};
    EXPECT_EQ(Lexer::tokenise(R"($\\)"), expected);
}

TEST(LexerLiteralOutsideQuotes, OnlySingleBackslash)
{
    const std::vector<Token> expected{Value{R"(\)"}};
    EXPECT_EQ(Lexer::tokenise(R"($\)"), expected);
}

// unlike $"\a", the backslash is kept
TEST(LexerLiteralOutsideQuotes, BackslashLetter)
{
    const std::vector<Token> expected{Value{R"(\a)"}};
    EXPECT_EQ(Lexer::tokenise(R"($\a)"), expected);
}

TEST(LexerLiteralOutsideQuotes, QuoteInMiddle)
{
    const std::vector<Token> expected{Value{R"(ab"c)"}};
    EXPECT_EQ(Lexer::tokenise(R"($ab"c)"), expected);
}

TEST(LexerLiteralOutsideQuotes, TrailingQuote)
{
    const std::vector<Token> expected{Value{R"(abc")"}};
    EXPECT_EQ(Lexer::tokenise(R"($abc")"), expected);
}

// the char after the first $ is $, not a quote, so this is not a quoted string
TEST(LexerLiteralOutsideQuotes, QuoteAfterSecondDollar)
{
    const std::vector<Token> expected{Value{R"($"abc")"}};
    EXPECT_EQ(Lexer::tokenise(R"($$"abc")"), expected);
}

// only quoted strings end without whitespace
TEST(LexerLiteralOutsideQuotes, DollarInMiddleIsOneToken)
{
    const std::vector<Token> expected{Value{"abc$def"}};
    EXPECT_EQ(Lexer::tokenise("$abc$def"), expected);
}

// ---------- whitespace inside quotes is kept (README: Whitespace) ----------

TEST(LexerQuotedWhitespace, KeepsMultipleSpaces)
{
    const std::vector<Token> expected{Value{"a   b"}};
    EXPECT_EQ(Lexer::tokenise(R"($"a   b")"), expected);
}

TEST(LexerQuotedWhitespace, KeepsTab)
{
    const std::vector<Token> expected{Value{"a\tb"}};
    EXPECT_EQ(Lexer::tokenise("$\"a\tb\""), expected);
}

TEST(LexerQuotedWhitespace, KeepsNewline)
{
    const std::vector<Token> expected{Value{"a\nb"}};
    EXPECT_EQ(Lexer::tokenise("$\"a\nb\""), expected);
}

TEST(LexerQuotedWhitespace, KeepsCarriageReturn)
{
    const std::vector<Token> expected{Value{"a\rb"}};
    EXPECT_EQ(Lexer::tokenise("$\"a\rb\""), expected);
}

// ---------- accepted near-empty values (README: Empty inputs) ----------

TEST(LexerNearEmptyValue, QuotedSingleSpace)
{
    const std::vector<Token> expected{Value{" "}};
    EXPECT_EQ(Lexer::tokenise(R"($" ")"), expected);
}

TEST(LexerNearEmptyValue, Zero)
{
    const std::vector<Token> expected{Value{0}};
    EXPECT_EQ(Lexer::tokenise(":0"), expected);
}

TEST(LexerNearEmptyValue, SingleCharString)
{
    const std::vector<Token> expected{Value{"a"}};
    EXPECT_EQ(Lexer::tokenise("$a"), expected);
}

// the empty string is still rejected when another token follows with no space
TEST(LexerNearEmptyValue, RejectsEmptyQuotedThenString)
{
    EXPECT_THROW(Lexer::tokenise(R"($""$a)"), const char *);
}

// ---------- whitespace as a delimiter (README: Whitespace) ----------

TEST(LexerWhitespace, ReadmeExample)
{
    const std::vector<Token> expected{Keyword::set, Value{5}, Value{6}};
    EXPECT_EQ(Lexer::tokenise("SET \t \n \r :5      :6"), expected);
}

// no whitespace, so GET$abc is one word, and it is not a keyword
TEST(LexerWhitespace, RejectsKeywordJoinedToValue)
{
    EXPECT_THROW(Lexer::tokenise("GET$abc"), const char *);
}

TEST(LexerWhitespace, RejectsIntJoinedToInt)
{
    EXPECT_THROW(Lexer::tokenise(":1:2"), const char *);
}

TEST(LexerWhitespace, RejectsIntJoinedToString)
{
    EXPECT_THROW(Lexer::tokenise(":1$a"), const char *);
}

// ---------- no whitespace needed after a closing quote (README: Whitespace) ----------

TEST(LexerAfterQuote, String)
{
    const std::vector<Token> expected{Value{"abc"}, Value{"def"}};
    EXPECT_EQ(Lexer::tokenise(R"($"abc"$def)"), expected);
}

TEST(LexerAfterQuote, Int)
{
    const std::vector<Token> expected{Value{"abc"}, Value{1}};
    EXPECT_EQ(Lexer::tokenise(R"($"abc":1)"), expected);
}

TEST(LexerAfterQuote, Keyword)
{
    const std::vector<Token> expected{Value{"abc"}, Keyword::get};
    EXPECT_EQ(Lexer::tokenise(R"($"abc"get)"), expected);
}

TEST(LexerAfterQuote, QuotedString)
{
    const std::vector<Token> expected{Value{"a"}, Value{"b"}};
    EXPECT_EQ(Lexer::tokenise(R"($"a"$"b")"), expected);
}

TEST(LexerAfterQuote, RejectsNonKeyword)
{
    EXPECT_THROW(Lexer::tokenise(R"($"abc"def)"), const char *);
}

// ---------- integer form (README: Misc) ----------

TEST(LexerIntForm, ReadmePlus511)
{
    const std::vector<Token> expected{Value{511}};
    EXPECT_EQ(Lexer::tokenise(":+511"), expected);
}

TEST(LexerIntForm, ReadmeMinus521)
{
    const std::vector<Token> expected{Value{-521}};
    EXPECT_EQ(Lexer::tokenise(":-521"), expected);
}

TEST(LexerIntForm, Readme5333)
{
    const std::vector<Token> expected{Value{5333}};
    EXPECT_EQ(Lexer::tokenise(":5333"), expected);
}

TEST(LexerIntForm, RejectsReadmeDecimal)
{
    EXPECT_THROW(Lexer::tokenise(":5.10"), const char *);
}

TEST(LexerIntForm, RejectsPlusBetweenDigits)
{
    EXPECT_THROW(Lexer::tokenise(":5+4"), const char *);
}

// splits into :5, + and 4; + and 4 have no prefix
TEST(LexerIntForm, RejectsSpacedSum)
{
    EXPECT_THROW(Lexer::tokenise(":5 + 4"), const char *);
}

// ---------- leading zeros are dropped (README: Misc) ----------

TEST(LexerLeadingZeros, ReadmeExample)
{
    const std::vector<Token> expected{Value{10}};
    EXPECT_EQ(Lexer::tokenise(":00000010"), expected);
}

TEST(LexerLeadingZeros, AllZeros)
{
    const std::vector<Token> expected{Value{0}};
    EXPECT_EQ(Lexer::tokenise(":0000"), expected);
}

TEST(LexerLeadingZeros, Negative)
{
    const std::vector<Token> expected{Value{-7}};
    EXPECT_EQ(Lexer::tokenise(":-007"), expected);
}

TEST(LexerLeadingZeros, Positive)
{
    const std::vector<Token> expected{Value{7}};
    EXPECT_EQ(Lexer::tokenise(":+007"), expected);
}

// more than 19 digits, but the value still fits
TEST(LexerLeadingZeros, MaxFits)
{
    const std::vector<Token> expected{Value{std::numeric_limits<int64_t>::max()}};
    EXPECT_EQ(Lexer::tokenise(":0009223372036854775807"), expected);
}

TEST(LexerLeadingZeros, MinFits)
{
    const std::vector<Token> expected{Value{std::numeric_limits<int64_t>::min()}};
    EXPECT_EQ(Lexer::tokenise(":-0009223372036854775808"), expected);
}

TEST(LexerLeadingZeros, RejectsOverflow)
{
    EXPECT_THROW(Lexer::tokenise(":0009223372036854775808"), const char *);
}
