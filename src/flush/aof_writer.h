#include "../types/value.h"
#include "../core/config.h"

#include <deque>
#include <array>
#include <atomic>
#include <vector>
#include <chrono>

using operation = std::pair<Value, Value_or_null>;

class Aof_writer
{
public:
    Aof_writer();

    ~Aof_writer();

    void m_push(operation op, size_t shard_num);

    // shuts down the AOF writer for all producers, not just the shard that called it.
    void m_shutdown();

private:
    // Each shard has a queue, must match in store.h
    std::array<std::deque<operation>, Config::SHARD_COUNT> m_queues{};
    std::atomic<bool> m_stop;
    std::vector<operation> buffer{};
    std::chrono::steady_clock::time_point next_fsync{};

    void drain_queues();

    void write_all();

    void write_buffer();

    void sync(bool force = false);

    void run();
};
