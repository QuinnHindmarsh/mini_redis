#pragma once
#include "../types/value.h" // Value, Value_or_null

#include <unordered_map> // someday: replace with my own open_map

class Store
{
public:
    Value_or_null get(const Value &key) const;

    void set(const Value &key, const Value &val);

private:
    std::unordered_map<Value, Value> m_map;
};
