#pragma once
#include "../types/value.h" // Value, Value_or_null

#include <unordered_map> // TODO: replace with my own open_map

class Store
{
public:
    // TODO: key/val are taken by value and then copied again into the map. const Value & for get; for set, move into the map (or take const refs).
    Value_or_null get(const Value &key) const;

    void set(Value key, Value val);

private:
    std::unordered_map<Value, Value> m_map;
};
