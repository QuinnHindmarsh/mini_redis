#pragma once
#include "../core/config.h"      // Config::SHARD_COUNT
#include "../flush/aof_writer.h" // Aof_writer
#include "../types/command.h"     // Command
#include "../types/value.h"       // Value, Value_or_null, Value_util::Value_type

#include <array>         // std::array
#include <cstddef>       // std::size_t
#include <cstdint>       // int64_t
#include <filesystem>    // std::filesystem::path
#include <mutex>         // std::mutex
#include <unordered_map> // someday: replace with my own open_map
#include <vector>

// Parameters the store keeps a copy of (in the map or the AOF queue) are taken by value and moved at their last use.
class Store
{
public:
    // aof_path: forwarded to the Aof_writer. Tests pass a temporary file instead of the real log.
    explicit Store(const std::filesystem::path &aof_path = Config::AOF_PATH);

    Value_or_null get(const Value &key) const;

    void set(Value key, Value val);

    // named del as delete is a C++ keyword
    bool del(Value key); // true if the key existed

    bool exists(const Value &key) const;

    Value_util::Value_type type(const Value &key) const;

    // A missing key counts as 0. Throws if the value is not numeric or the result would overflow.
    int64_t incr(Value key); // returns the new value
    int64_t decr(Value key);

    // Replays commands from Aof_reader::to_commands into the maps WITHOUT logging them to the AOF,
    // so restarting doesn't append a second copy of the log to itself.
    // Only SET and DEL are accepted (the only commands the reader produces); anything else throws std::invalid_argument.
    void restore(const std::vector<Command> &commands);

private:
    // SHARD_COUNT is set in config.h. It is constexpr, so it can be used as a std::array size.
    // hash & SHARD_MASK == hash % SHARD_COUNT only because config.h asserts SHARD_COUNT is a power of 2
    static constexpr std::size_t SHARD_MASK{Config::SHARD_COUNT - 1};

    // m_maps[i] is guarded by m_mutexes[i]. Mutable so the locks can be taken inside const methods.
    std::array<std::unordered_map<Value, Value>, Config::SHARD_COUNT> m_maps{};
    mutable std::array<std::mutex, Config::SHARD_COUNT> m_mutexes{};
    Aof_writer m_writer;

    std::size_t get_shard_num(const Value &key) const;

    // The type check, overflow check and write live here, not in the executor, so they all
    // happen under the one shard lock. An executor doing get then set would let two INCRs both read 5 and both write 6.
    int64_t increment_by(Value key, int64_t delta);
};
