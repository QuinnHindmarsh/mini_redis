#pragma once

#include <gtest/gtest.h> // testing::UnitTest

#include <unistd.h> // getpid

#include <filesystem>   // std::filesystem::path, std::filesystem::temp_directory_path, std::filesystem::remove
#include <fstream>      // std::ifstream, std::ofstream
#include <iterator>     // std::istreambuf_iterator
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <system_error> // std::error_code

// A fresh AOF path for one test, deleted when the test ends (RAII), so no test touches logs/operations.aof.
// Named after the test, plus the pid so the normal and TSan test binaries can run at the same time.
// suffix: lets one test have more than one file.
class Temp_aof
{
public:
    explicit Temp_aof(std::string_view suffix = "")
        : m_path{std::filesystem::temp_directory_path() /
                 ("mini_redis_" + std::string{testing::UnitTest::GetInstance()->current_test_info()->name()} +
                  std::string{suffix} + "_" + std::to_string(getpid()) + ".aof")}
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
inline std::string read_file(const std::filesystem::path &path)
{
    std::ifstream file{path, std::ios::binary};
    return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

// Replaces the file with exactly these bytes.
inline void write_file(const std::filesystem::path &path, std::string_view contents)
{
    std::ofstream file{path, std::ios::binary};
    file << contents;
}
