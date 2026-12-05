#include "../types/value.h"

#include <deque>
#include <array>

class Aof_writer
{
public:
private:
    static constexpr int PRODUCERS{32};

    std::array<std::deque<std::pair<Value, Value_or_null>>, PRODUCERS> queues{};
};
