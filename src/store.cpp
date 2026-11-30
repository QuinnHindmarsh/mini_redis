#include <unordered_map>
#include <variant> //std::visit

#include "types.h"
#include "store.h"

Value_or_null Store::get(Value key)
{
    auto itr = m_map.find(key);
    if (itr == m_map.end())
    {
        return Value_or_null{};
    }
    return Value_util::value_to_value_or_null(it->second);
}

void Store::set(Value key, Value val)
{
    m_map[key] = val;
}
