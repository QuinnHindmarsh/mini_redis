#include "store.h"
#include "../types/error.h" // Error, Error_code
#include "../types/value.h" // Value, Value_or_null, Value_util::Value_type, Value_util::to_string, Value_util::to_value_type, Value_util::value_to_value_or_null

#include <cstdint> // int64_t
#include <limits>  // std::numeric_limits
#include <unordered_map>
#include <variant> // std::holds_alternative, std::get
#include <mutex>

Value_or_null Store::get(const Value &key) const
{
    std::lock_guard lock{m_mutex};
    auto itr = m_map.find(key);
    if (itr == m_map.end())
    {

        return Value_or_null{};
    }
    return Value_util::value_to_value_or_null(itr->second);
}

void Store::set(const Value &key, const Value &val)
{
    std::lock_guard lock{m_mutex};
    m_map[key] = val;
}

bool Store::del(const Value &key)
{
    std::lock_guard lock{m_mutex};

    // erase returns how many elements it removed, which is 0 or 1 as keys are unique
    return m_map.erase(key) == 1;
}

bool Store::exists(const Value &key) const
{
    std::lock_guard lock{m_mutex};
    return m_map.contains(key);
}

Value_util::Value_type Store::type(const Value &key) const
{
    std::lock_guard lock{m_mutex};
    auto itr = m_map.find(key);
    if (itr == m_map.end())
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

int64_t Store::increment_by(const Value &key, int64_t delta)
{
    std::lock_guard lock{m_mutex};

    // Emplaces 0 if the key does not exist
    auto itr{m_map.try_emplace(key, Value{int64_t{0}}).first};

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
