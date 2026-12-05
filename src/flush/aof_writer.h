#include "../types/value.h"
#include "../core/config.h"

#include <deque>
#include <array>
#include <atomic>
#include <vector>
#include <chrono>

using operation = std::pair<Value, Value_or_null>;

template <std::size_t Producers>
class Aof_writer
{
public:
    // Initalised to match the number of shards in store.h, each shard has 1 queue.
    Aof_writer();

    ~Aof_writer();

    void push(operation op, size_t shard_num);

    // shuts down the AOF writer for all producers, not just the shard that called it.
    void shutdown();

private:
    std::array<std::deque<operation>, Producers> m_queues{};
    std::atomic<bool> m_stop;
    std::vector<operation> m_buffer{};
    std::chrono::steady_clock::time_point m_next_fsync{};

    void drain_queues();

    void write_all();

    void write_buffer();

    void sync(bool force = false);

    void run();
};
