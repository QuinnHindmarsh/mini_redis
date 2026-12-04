#include "store.h"
#include "../types/error.h" // Error, Error_code
#include "../types/value.h" // Value, Value_or_null, Value_util::Value_type, Value_util::to_string, Value_util::to_value_type, Value_util::value_to_value_or_null

#include <cstddef>    // std::size_t
#include <cstdint>    // int64_t
#include <functional> // std::hash
#include <limits>     // std::numeric_limits
#include <mutex>      // std::mutex, std::lock_guard
#include <unordered_map>
#include <variant> // std::holds_alternative, std::get

Value_or_null Store::get(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> const &map = m_maps[shard_num];

    std::lock_guard lock{mutex};

    auto itr = map.find(key);
    if (itr == map.end())
    {

        return Value_or_null{};
    }
    return Value_util::value_to_value_or_null(itr->second);
}

void Store::set(const Value &key, const Value &val)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> &map = m_maps[shard_num];

    std::lock_guard lock{mutex};
    map[key] = val;
}

bool Store::del(const Value &key)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> &map = m_maps[shard_num];

    std::lock_guard lock{mutex};

    // erase returns how many elements it removed, which is 0 or 1 as keys are unique
    return map.erase(key) == 1;
}

bool Store::exists(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> const &map = m_maps[shard_num];

    std::lock_guard lock{mutex};
    return map.contains(key);
}

Value_util::Value_type Store::type(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> const &map = m_maps[shard_num];

    std::lock_guard lock{mutex};
    auto itr = map.find(key);
    if (itr == map.end())
    {
        return Value_util::Value_type::none;
    }
    return Value_util::to_value_type(itr->second);
}

// No need to aquire lock - It happens in increment_by()
int64_t Store::incr(const Value &key)
{
    return increment_by(key, 1);
}

// No need to aquire lock - It happens in increment_by()
int64_t Store::decr(const Value &key)
{
    return increment_by(key, -1);
}

// private
std::size_t Store::get_shard_num(const Value &key) const
{
    return std::hash<Value>{}(key)&SHARD_MASK;
}

int64_t Store::increment_by(const Value &key, int64_t delta)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexs[shard_num];
    std::unordered_map<Value, Value> &map = m_maps[shard_num];

    std::lock_guard lock{mutex};

    // Emplaces 0 if the key does not exist
    auto itr{map.try_emplace(key, Value{int64_t{0}}).first};

    if (!std::holds_alternative<int64_t>(itr->second))
    {
        throw Error{Error_code::store_value_not_integer, Value_util::to_string(key)};
    }
    const int64_t current{std::get<int64_t>(itr->second)};

    // Checked before adding, as signed overflow is UB
    if ((delta > 0 && current > std::numeric_limits<int64_t>::max() - delta) ||
        (delta < 0 && current < std::numeric_limits<int64_t>::min() - delta))
    {
        throw Error{Error_code::value_out_of_range, Value_util::to_string(key)};
    }

    const int64_t result{current + delta};
    itr->second = result;
    return result;
}
