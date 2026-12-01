#include "store.h"
#include "../types/value.h" // Value, Value_or_null, Value_util::value_to_value_or_null

#include <unordered_map>

Value_or_null Store::get(const Value &key) const
{
    auto itr = m_map.find(key);
    if (itr == m_map.end())
    {

        return Value_or_null{};
    }
    return Value_util::value_to_value_or_null(itr->second);
}

void Store::set(const Value &key, const Value &val)
{
    m_map[key] = val;
}
