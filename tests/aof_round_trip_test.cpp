#include "../src/flush/aof_reader.h" // Aof_reader::to_commands
#include "../src/store/execute.h"    // Executor::execute
#include "../src/store/store.h"      // Store
#include "../src/types/command.h"    // Command
#include "../src/types/keyword.h"    // Keyword
#include "../src/types/value.h"      // Value, Value_or_null, Value_util::to_string
#include "temp_aof.h"                // Temp_aof

#include <gtest/gtest.h> // TEST, ASSERT_EQ, EXPECT_EQ

#include <cstddef>    // std::size_t
#include <cstdint>    // std::int64_t
#include <filesystem> // std::filesystem::path
#include <fstream>    // std::ifstream
#include <limits>     // std::numeric_limits
#include <map>
#include <string>     // std::string, std::getline
#include <utility>    // std::pair
#include <vector>

// store A -> writer A -> file A -> reader -> execute on store B -> writer B -> file B.
// If the reader gives back exactly what was logged, replaying it logs exactly the same thing again.
//
// Store has no shutdown(): destroying it destroys its writer, which must write everything still queued.
// So each store lives in its own scope, and its file is read only after that scope ends.

namespace
{
    // Each key's lines, in file order. Keyed by the key's text, i.e. everything before the first space,
    // so no key in this test may contain a space (values can).
    // Only per-shard order is promised, so lines for different keys may interleave differently in A and B.
    std::map<std::string, std::vector<std::string>> lines_by_key(const std::filesystem::path &path)
    {
        std::ifstream file{path};
        std::map<std::string, std::vector<std::string>> lines{};
        std::string line{};
        while (std::getline(file, line))
        {
            lines[line.substr(0, line.find(' '))].push_back(line);
        }
        return lines;
    }
}

TEST(AofRoundTrip, ReplayLogsTheSameOps)
{
    constexpr std::int64_t max{std::numeric_limits<std::int64_t>::max()};
    constexpr std::int64_t min{std::numeric_limits<std::int64_t>::min()};

    const std::vector<Command> commands{
        Command{Keyword::set, {Value{"a"}, Value{1}}},
        Command{Keyword::set, {Value{1}, Value{"abc"}}},
        Command{Keyword::set, {Value{"path"}, Value{"C:\\dir \"quoted\" words"}}}, // escapes and spaces in a value
        Command{Keyword::set, {Value{2}, Value{max}}},
        Command{Keyword::set, {Value{3}, Value{min}}},
        Command{Keyword::get, {Value{"a"}}},  // read: not logged
        Command{Keyword::exists, {Value{1}}}, // read: not logged
        Command{Keyword::incr, {Value{"a"}}},   // logged as set $a :2
        Command{Keyword::decr, {Value{4}}},     // missing key: logged as set :4 :-1
        Command{Keyword::incr, {Value{"new"}}}, // missing key: logged as set $new :1
        Command{Keyword::del, {Value{1}}},      // logged as :1 _
        Command{Keyword::set, {Value{"a"}, Value{"now a string"}}}, // int -> string on the same key
    };
    constexpr std::size_t write_count{10}; // every command above except the GET and EXISTS

    // What store B must hold after the replay (readme API).
    const std::vector<std::pair<Value, Value_or_null>> expected_state{
        {Value{"a"}, Value_or_null{"now a string"}},
        {Value{1}, Value_or_null{}},
        {Value{"path"}, Value_or_null{"C:\\dir \"quoted\" words"}},
        {Value{2}, Value_or_null{max}},
        {Value{3}, Value_or_null{min}},
        {Value{4}, Value_or_null{-1}},
        {Value{"new"}, Value_or_null{1}},
    };

    const Temp_aof aof_a{"_a"};
    const Temp_aof aof_b{"_b"};

    {
        Store store_a{aof_a.path()};
        for (const Command &cmd : commands)
        {
            Executor::execute(cmd, store_a);
        }
    }

    const std::vector<Command> replay{Aof_reader::to_commands(aof_a.path())};
    // Also stops the file comparison below passing because both files are empty.
    ASSERT_EQ(replay.size(), write_count);

    {
        Store store_b{aof_b.path()};
        for (const Command &cmd : replay)
        {
            Executor::execute(cmd, store_b);
        }

        for (const auto &[key, value] : expected_state)
        {
            EXPECT_EQ(store_b.get(key), value) << "key " << Value_util::to_string(key);
        }
    }

    EXPECT_EQ(lines_by_key(aof_b.path()), lines_by_key(aof_a.path()));
}
