#pragma once
#include "../types/value.h" // Value, Value_or_null, Value_util::Value_type

#include <cstdint>       // int64_t
#include <unordered_map> // someday: replace with my own open_map
#include <mutex>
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
    std::unordered_map<Value, Value> m_map{};
    mutable std::mutex m_mutex; // gaurds m_map. Mutable so it can be used inside const methods.

    // The type check, overflow check and write live here, not in the executor, so later they can all
    // happen under the one shard lock. An executor doing get then set would let two INCRs both read 5 and both write 6.
    int64_t increment_by(const Value &key, int64_t delta);
};
