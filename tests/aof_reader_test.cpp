#include "../src/flush/aof_reader.h" // Aof_reader::to_commands
#include "../src/types/command.h"    // Command
#include "../src/types/keyword.h"    // Keyword
#include "../src/types/value.h"      // Value
#include "temp_aof.h"                // Temp_aof, write_file

#include <gtest/gtest.h> // TEST, ASSERT_EQ, EXPECT_EQ, EXPECT_TRUE

#include <cstddef> // std::size_t
#include <vector>

// Each test writes the AOF file by hand, in the format the writer produces (see aof_writer_test.cpp),
// so these tests only exercise the reader. aof_round_trip_test.cpp checks store -> writer -> reader -> execute.
// Every line is "<key> <value_or_null>": a value becomes SET key value, and _ (null) becomes DEL key.

namespace
{
    // SOMEDAY: add == operator to command
    // Command has no operator==, so compare field by field. The index says which command differs.
    void expect_commands(const std::vector<Command> &actual, const std::vector<Command> &expected)
    {
        ASSERT_EQ(actual.size(), expected.size());
        for (std::size_t i{0}; i < actual.size(); ++i)
        {
            EXPECT_EQ(actual[i].keyword, expected[i].keyword) << "command " << i;
            EXPECT_EQ(actual[i].args, expected[i].args) << "command " << i;
        }
    }
}

// The header promises this: on the first run there is no log yet.
TEST(AofReader, MissingFileGivesNoCommands)
{
    const Temp_aof aof{}; // the constructor deletes the file, so it doesn't exist

    EXPECT_TRUE(Aof_reader::to_commands(aof.path()).empty());
}

// The file opens, but has no lines. A different path from the missing file.
TEST(AofReader, EmptyFileGivesNoCommands)
{
    const Temp_aof aof{};
    write_file(aof.path(), "");

    EXPECT_TRUE(Aof_reader::to_commands(aof.path()).empty());
}

// Every key/value type combination, a quoted string with a space, and a repeated key.
// The repeated key must come back in file order, or replay would leave $a as :1 instead of :2.
TEST(AofReader, EachLineIsOneSet)
{
    const Temp_aof aof{};
    write_file(aof.path(),
               R"($"a" :1)" "\n"
               R"(:1 $"abc")" "\n"
               R"($"multiple words" :-5)" "\n"
               R"($"a" :2)" "\n");

    expect_commands(Aof_reader::to_commands(aof.path()),
                    {Command{Keyword::set, {Value{"a"}, Value{1}}},
                     Command{Keyword::set, {Value{1}, Value{"abc"}}},
                     Command{Keyword::set, {Value{"multiple words"}, Value{-5}}},
                     Command{Keyword::set, {Value{"a"}, Value{2}}}});
}

// Command args can't hold null, so a logged DEL (key _) comes back as DEL key.
TEST(AofReader, NullValueIsDel)
{
    const Temp_aof aof{};
    write_file(aof.path(),
               R"($"a" :1)" "\n"
               R"($"a" _)" "\n");

    expect_commands(Aof_reader::to_commands(aof.path()),
                    {Command{Keyword::set, {Value{"a"}, Value{1}}},
                     Command{Keyword::del, {Value{"a"}}}});
}

// The writer escapes \ and " (aof_writer_test.cpp EscapesQuotesAndBackslashes); the reader must undo it.
TEST(AofReader, UnescapesQuotesAndBackslashes)
{
    const Temp_aof aof{};
    write_file(aof.path(), R"($"say \"hi\"" $"C:\\dir")" "\n");

    expect_commands(Aof_reader::to_commands(aof.path()),
                    {Command{Keyword::set, {Value{"say \"hi\""}, Value{"C:\\dir"}}}});
}

// SOON: test error handling (e.g. a malformed line, or a last line cut off by a crash with no '\n').
// For now any input the writer couldn't have produced is UB.
