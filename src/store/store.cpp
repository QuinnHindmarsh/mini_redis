#include "store.h"
#include "../flush/aof_writer.h" // Aof_writer::push
#include "../types/command.h"    // Command
#include "../types/error.h"      // Error, Error_code
#include "../types/keyword.h"    // Keyword
#include "../types/value.h"      // Value, Value_or_null, Value_util::Value_type, Value_util::to_string, Value_util::to_value_type, Value_util::value_to_value_or_null

#include <array>
#include <cstddef>    // std::size_t
#include <cstdint>    // int64_t
#include <filesystem> // std::filesystem::path
#include <functional> // std::hash
#include <limits>     // std::numeric_limits
#include <mutex>      // std::mutex, std::lock_guard
#include <stdexcept>  // std::invalid_argument
#include <unordered_map>
#include <utility> // std::move
#include <variant> // std::holds_alternative, std::get
#include <vector>

Store::Store(const std::filesystem::path &aof_path)
    : m_writer{aof_path}
{
}

Value_or_null Store::get(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
    const std::unordered_map<Value, Value> &map = m_maps[shard_num];
    std::lock_guard lock{mutex};

    auto itr = map.find(key);
    if (itr == map.end())
    {
        return Value_or_null{};
    }
    return Value_util::value_to_value_or_null(itr->second);
}

void Store::set(Value key, Value val)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
    std::unordered_map<Value, Value> &map = m_maps[shard_num];

    std::lock_guard lock{mutex};
    // map[key] only copies key when it inserts a new entry, so overwriting an existing key costs no key copy.
    // The AOF entry then takes key by move.
    map[key] = val;
    // SOMEDAY value_to_value_or_null takes const Value &, so this copies val a second time. A Value && overload would let val be moved here.
    m_writer.push({std::move(key), Value_util::value_to_value_or_null(val)}, shard_num);
}

bool Store::del(Value key)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
    std::unordered_map<Value, Value> &map = m_maps[shard_num];
    std::lock_guard lock{mutex};

    // erase returns how many elements it removed, which is 0 or 1 as keys are unique
    const bool erased{map.erase(key) == 1};

    m_writer.push({std::move(key), Value_or_null{}}, shard_num);
    return erased;
}

bool Store::exists(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
    const std::unordered_map<Value, Value> &map = m_maps[shard_num];
    std::lock_guard lock{mutex};

    return map.contains(key);
}

Value_util::Value_type Store::type(const Value &key) const
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
    const std::unordered_map<Value, Value> &map = m_maps[shard_num];
    std::lock_guard lock{mutex};

    auto itr = map.find(key);
    if (itr == map.end())
    {
        return Value_util::Value_type::none;
    }
    return Value_util::to_value_type(itr->second);
}

// No need to acquire lock - It happens in increment_by()
int64_t Store::incr(Value key)
{
    return increment_by(std::move(key), 1);
}

// No need to acquire lock - It happens in increment_by()
int64_t Store::decr(Value key)
{
    return increment_by(std::move(key), -1);
}

void Store::restore(const std::vector<Command> &commands)
{
    for (const Command &cmd : commands)
    {
        const Value &key{cmd.args.at(0)};
        std::size_t shard_num = get_shard_num(key);
        std::unordered_map<Value, Value> &map = m_maps[shard_num];

        std::lock_guard lock{m_mutexes[shard_num]};

        // No m_writer.push here: these ops are already in the AOF.
        if (cmd.keyword == Keyword::set)
        {
            map[key] = cmd.args.at(1);
        }
        else if (cmd.keyword == Keyword::del)
        {
            map.erase(key);
        }
        else
        {
            throw std::invalid_argument{"Store::restore: only SET and DEL can be restored"};
        }
    }
}

// private
std::size_t Store::get_shard_num(const Value &key) const
{
    return std::hash<Value>{}(key)&SHARD_MASK;
}

int64_t Store::increment_by(Value key, int64_t delta)
{
    std::size_t shard_num = get_shard_num(key);
    std::mutex &mutex = m_mutexes[shard_num];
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

    // Last use of key: the error messages above need it, so it is only moved here
    m_writer.push({std::move(key), result}, shard_num);
    return result;
}
