#pragma once
#include "types/value.h"

#include <unordered_map> // std::unordered_map. TODO: replace with my own open_map

class Store
{
public:
    Value_or_null get(Value key);

    void set(Value key, Value val);

private:
    std::unordered_map<Value, Value> m_map;
};
