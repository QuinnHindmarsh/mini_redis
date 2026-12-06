#pragma once
#include "../core/config.h" // Config::SHARD_COUNT
#include "../types/fd.h"    // Fd
#include "../types/value.h" // Value, Value_or_null

#include <array>
#include <atomic>     // std::atomic
#include <chrono>     // std::chrono::steady_clock
#include <cstddef>    // std::size_t
#include <deque>
#include <filesystem> // std::filesystem::path
#include <mutex>      // std::mutex
#include <string>
#include <string_view>
#include <thread>  // std::thread
#include <utility> // std::pair
#include <vector>

using operation = std::pair<Value, Value_or_null>;

class Aof_writer
{
public:
    // One queue per store shard (Config::SHARD_COUNT).
    // path: the AOF file to append to. Tests pass a temporary file instead of the real log.
    explicit Aof_writer(const std::filesystem::path &path = Config::AOF_PATH);

    ~Aof_writer();

    void push(operation op, std::size_t shard_num);

    // shuts down the AOF writer for all producers, not just the shard that called it.
    void shutdown();

private:
    // m_queues[i] is guarded by m_queue_mutexes[i].
    // The shard lock only stops two producers pushing at once; the writer thread popping needs this lock too.
    std::array<std::deque<operation>, Config::SHARD_COUNT> m_queues{};
    std::array<std::mutex, Config::SHARD_COUNT> m_queue_mutexes{};
    std::atomic<bool> m_stop{false};
    std::vector<operation> m_buffer{};
    std::chrono::steady_clock::time_point m_next_fsync{};
    Fd m_fd{};
    std::string m_out{}; // declared here to prevent reallocation
    bool m_dirty{false};

    std::thread m_thread{};

    void drain_queues();

    void write_all(std::string_view data);

    // writes all elements into the page cache
    void write_buffer();

    // syncs everything in the page cache with the disk. No checks of m_next_fsync.
    void sync();

    void run();
};
