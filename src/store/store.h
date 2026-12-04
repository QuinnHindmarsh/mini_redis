#pragma once
#include "../types/value.h" // Value, Value_or_null, Value_util::Value_type

#include <array>         // std::array
#include <cstddef>       // std::size_t
#include <cstdint>       // int64_t
#include <mutex>         // std::mutex
#include <unordered_map> // someday: replace with my own open_map

class Store
{
public:
    Value_or_null get(const Value &key) const;

    void set(const Value &key, const Value &val);

    // named del as delete is a C++ keyword
    bool del(const Value &key); // true if the key existed

    bool exists(const Value &key) const;

    Value_util::Value_type type(const Value &key) const;

    // A missing key counts as 0. Throws if the value is not numeric or the result would overflow.
    int64_t incr(const Value &key); // returns the new value
    int64_t decr(const Value &key);

private:
    // static constexpr: one compile-time constant shared by every Store, usable as a std::array size.
    static constexpr std::size_t SHARD_COUNT{32};
    // hash & SHARD_MASK == hash % SHARD_COUNT only when SHARD_COUNT is a power of 2
    static_assert((SHARD_COUNT & (SHARD_COUNT - 1)) == 0, "SHARD_COUNT must be a power of 2");
    static constexpr std::size_t SHARD_MASK{SHARD_COUNT - 1};

    // m_maps[i] is guarded by m_mutexs[i]. Mutable so the locks can be taken inside const methods.
    std::array<std::unordered_map<Value, Value>, SHARD_COUNT> m_maps{};
    mutable std::array<std::mutex, SHARD_COUNT> m_mutexs{};

    std::size_t get_shard_num(const Value &key) const;

    // The type check, overflow check and write live here, not in the executor, so they all
    // happen under the one shard lock. An executor doing get then set would let two INCRs both read 5 and both write 6.
    int64_t increment_by(const Value &key, int64_t delta);
};
