#pragma once
#include "types.h"
#include <unordered_map> //TODO: replace with my own open_map

class Store
{
public:
    Value get(Value key);

    void set(Value key, Value val);

private:
    std::unordered_map<Value, Value> m_mp;
};
