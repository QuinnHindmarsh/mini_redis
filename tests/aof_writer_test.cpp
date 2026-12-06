#include "../src/core/config.h"      // Config::SHARD_COUNT
#include "../src/flush/aof_writer.h" // Aof_writer
#include "../src/types/value.h"      // Value, Value_or_null

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_TRUE, testing::UnitTest

#include <unistd.h> // getpid

#include <chrono>       // std::chrono::milliseconds, std::chrono::steady_clock
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <cstdint>      // std::int64_t
#include <filesystem>   // std::filesystem::path, std::filesystem::temp_directory_path, std::filesystem::remove
#include <fstream>      // std::ifstream, std::ofstream
#include <iterator>     // std::istreambuf_iterator
#include <latch>        // std::latch
#include <string>       // std::string, std::getline, std::to_string
#include <system_error> // std::error_code
#include <thread>       // std::thread, std::this_thread::sleep_for
#include <unordered_map>
#include <vector>

// Destroying a writer without calling shutdown() is UB, so every test calls shutdown() before its scope ends.

namespace
{
    // A fresh AOF path for one test, deleted when the test ends (RAII), so no test touches logs/operations.aof.
    // Named after the test, plus the pid so the normal and TSan test binaries can run at the same time.
    class Temp_aof
    {
    public:
        Temp_aof()
            : m_path{std::filesystem::temp_directory_path() /
                     ("mini_redis_" + std::string{testing::UnitTest::GetInstance()->current_test_info()->name()} +
                      "_" + std::to_string(getpid()) + ".aof")}
        {
            std::filesystem::remove(m_path); // left over from an earlier run that crashed
        }

        // The error_code overload never throws: a throw from a destructor would call std::terminate.
        ~Temp_aof()
        {
            std::error_code ignored{};
            std::filesystem::remove(m_path, ignored);
        }

        Temp_aof(const Temp_aof &) = delete;
        Temp_aof &operator=(const Temp_aof &) = delete;

        const std::filesystem::path &path() const { return m_path; }

    private:
        std::filesystem::path m_path;
    };

    // The whole file, byte for byte. Empty if the file doesn't exist.
    std::string read_file(const std::filesystem::path &path)
    {
        std::ifstream file{path, std::ios::binary};
        return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }

    // Every line of the file, without its '\n'.
    std::vector<std::string> read_lines(const std::filesystem::path &path)
    {
        std::ifstream file{path};
        std::vector<std::string> lines{};
        std::string line{};
        while (std::getline(file, line))
        {
            lines.push_back(line);
        }
        return lines;
    }
}

// Replay needs the exact text: string, int and null, one space between key and value, '\n' after every op.
// All on one shard, so the file order must match the push order.
TEST(AofWriter, EachOpIsOneLine)
{
    const Temp_aof aof{};
    {
        Aof_writer writer{aof.path()};
        writer.push({Value{"a"}, Value_or_null{1}}, 0);
        writer.push({Value{1}, Value_or_null{"abc"}}, 0);
        writer.push({Value{"multiple words"}, Value_or_null{-5}}, 0);
        writer.push({Value{"a"}, Value_or_null{}}, 0);
        writer.shutdown();
    }

    EXPECT_EQ(read_file(aof.path()),
              R"($"a" :1)" "\n"
              R"(:1 $"abc")" "\n"
              R"($"multiple words" :-5)" "\n"
              R"($"a" _)" "\n");
}

// Stored strings hold no escapes; the writer adds them, so the lexer reads each line back unchanged.
// Without \\, the lexer would read $"C:\dir" back as C:dir (readme: "\a" becomes "a").
TEST(AofWriter, EscapesQuotesAndBackslashes)
{
    const Temp_aof aof{};
    {
        Aof_writer writer{aof.path()};
        writer.push({Value{"say \"hi\""}, Value_or_null{"C:\\dir"}}, 0);
        writer.shutdown();
    }

    EXPECT_EQ(read_file(aof.path()), R"($"say \"hi\"" $"C:\\dir")" "\n");
}

// One producer per shard, all pushing while the writer drains, as the store does.
// Catches ops that are lost, written twice or reordered within a shard. Also gives TSan concurrent pushes and pops.
// Only per-shard order is promised, so lines from different shards may interleave.
TEST(AofWriter, OneProducerPerShard)
{
    constexpr std::int64_t pushes_per_shard{1000};
    // The writer drains every ~10ms. Pausing every 50 pushes spreads each producer over several drains,
    // instead of finishing all 1000 pushes before the first drain.
    constexpr std::int64_t pushes_between_pauses{50};

    const Temp_aof aof{};
    {
        Aof_writer writer{aof.path()};
        // Every producer waits here until all have started, so they really push at the same time.
        std::latch start{static_cast<std::ptrdiff_t>(Config::SHARD_COUNT)};

        std::vector<std::thread> producers{};
        for (std::size_t shard{0}; shard < Config::SHARD_COUNT; ++shard)
        {
            producers.emplace_back([&writer, &start, shard]
                                   {
                const Value key{static_cast<std::int64_t>(shard)};
                start.arrive_and_wait();
                for (std::int64_t i{0}; i < pushes_per_shard; ++i)
                {
                    writer.push({key, Value_or_null{i}}, shard);
                    if (i % pushes_between_pauses == pushes_between_pauses - 1)
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds{1});
                    }
                } });
        }
        for (std::thread &producer : producers)
        {
            producer.join();
        }
        writer.shutdown();
    }

    const std::vector<std::string> lines{read_lines(aof.path())};
    EXPECT_EQ(lines.size(), Config::SHARD_COUNT * static_cast<std::size_t>(pushes_per_shard));

    // Each key's values, in file order
    std::unordered_map<std::string, std::vector<std::string>> values_by_key{};
    for (const std::string &line : lines)
    {
        const std::size_t space{line.find(' ')};
        values_by_key[line.substr(0, space)].push_back(line.substr(space + 1));
    }

    std::vector<std::string> expected{};
    for (std::int64_t i{0}; i < pushes_per_shard; ++i)
    {
        expected.push_back(":" + std::to_string(i));
    }

    for (std::size_t shard{0}; shard < Config::SHARD_COUNT; ++shard)
    {
        const std::string key{":" + std::to_string(shard)};
        const std::vector<std::string> &actual{values_by_key[key]};
        // EXPECT_TRUE rather than EXPECT_EQ: a failing EXPECT_EQ would print both 1000-element vectors
        EXPECT_TRUE(actual == expected) << key << " has " << actual.size()
                                        << " values; expected :0 to :999, each once, in order";
    }
}

// Every other test reads after shutdown(), so they would all pass even if nothing were written until then.
// The overview promises a write about every 10ms, so a crash loses at most ~10ms of ops.
// The limit is 500ms rather than 10ms so slow scheduling under TSan or WSL2 can't fail this at random.
TEST(AofWriter, WritesBeforeShutdown)
{
    constexpr std::chrono::milliseconds time_limit{500};
    constexpr std::chrono::milliseconds poll_interval{10};
    const std::string expected{R"($"a" :1)" "\n"};

    const Temp_aof aof{};
    std::string contents{}; // the file as last read, while the writer was still running
    {
        Aof_writer writer{aof.path()};
        writer.push({Value{"a"}, Value_or_null{1}}, 0);

        const auto deadline{std::chrono::steady_clock::now() + time_limit};
        while (contents != expected && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(poll_interval);
            contents = read_file(aof.path());
        }
        writer.shutdown();
    }

    EXPECT_EQ(contents, expected) << "the file as read within 500ms of the push, before shutdown()";
}

// A restart must add to the log, not wipe it.
TEST(AofWriter, AppendsToExistingFile)
{
    const Temp_aof aof{};
    {
        std::ofstream existing{aof.path()};
        existing << R"($"old" :1)" "\n";
    } // closed here, so the line is in the file before the writer opens it

    {
        Aof_writer writer{aof.path()};
        writer.push({Value{"new"}, Value_or_null{2}}, 0);
        writer.shutdown();
    }

    EXPECT_EQ(read_file(aof.path()),
              R"($"old" :1)" "\n"
              R"($"new" :2)" "\n");
}

// SOON: test errors (e.g. the AOF file can't be opened) once the writer's error handling is decided.
