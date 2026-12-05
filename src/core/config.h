#pragma once
#include <cstddef> // std::size_t
#include <cstdint> // std::uint16_t

// Compile-time settings for the server. Change a value here and rebuild.
namespace Config
{
    // Port the server listens on. 6379 is real Redis's default.
    inline constexpr std::uint16_t PORT{6379};

    // Worker threads in the pool. Each worker serves one client connection at a time,
    // so this is also the max number of clients served at once.
    inline constexpr std::size_t THREAD_COUNT{16};

    // Number of store shards, each with its own map and lock.
    inline constexpr std::size_t SHARD_COUNT{32};
    // Store picks a shard with hash & (SHARD_COUNT - 1), which equals hash % SHARD_COUNT only for powers of 2
    static_assert((SHARD_COUNT & (SHARD_COUNT - 1)) == 0, "Config::SHARD_COUNT must be a power of 2");

    // Longest request line a client may send, in bytes. A longer line disconnects the client.
    inline constexpr std::size_t MAX_LINE{1024 * 16};

    // Bytes read from a client socket per recv() call.
    inline constexpr std::size_t RECV_BUFFER_SIZE{1024};
}
