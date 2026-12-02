#include "execute.h"
#include "../types/command.h" // Command
#include "../types/error.h"   // Error, Error_code
#include "../types/keyword.h" // Keyword
#include "../types/value.h"   // Value, Value_util::to_string, Value_util::value_type_to_string
#include "store.h"            // Store

#include <string>

namespace Executor
{

    std::string execute(const Command &cmd, Store &store)
    {

        switch (cmd.keyword)
        {
        case Keyword::ping:
            return "+PONG";
        case Keyword::set:
            store.set(cmd.args[0], cmd.args[1]);
            return "+OK";
        case Keyword::get:
            return Value_util::to_string(store.get(cmd.args[0]));
        case Keyword::del:
            return store.del(cmd.args[0]) ? ":1" : ":0";
        case Keyword::exists:
            return store.exists(cmd.args[0]) ? ":1" : ":0";
        case Keyword::type:
            return static_cast<std::string>(Value_util::value_type_to_string(store.type(cmd.args[0])));
        case Keyword::incr:
            return Value_util::to_string(Value{store.incr(cmd.args[0])});
        case Keyword::decr:
            return Value_util::to_string(Value{store.decr(cmd.args[0])});
        case Keyword::num_keywords:
            break;
        }
        throw Error{Error_code::executor_not_implemented};
    }

}
