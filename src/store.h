#pragma once
#include <unordered_map> //TODO: replace with my own open_map

#include "types.h"

class Store
{
public:
    Value_or_null get(Value key);

    void set(Value key, Value val);

private:
    std::unordered_map<Value, Value> m_map;
};
