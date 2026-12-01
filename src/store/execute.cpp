#include "execute.h"
#include "../types/command.h" // Command
#include "../types/error.h"   // Error, Error_code
#include "../types/keyword.h" // Keyword
#include "../types/value.h"   // Value_util::to_string
#include "store.h"            // Store

#include <string>

namespace Executor
{

    std::string execute(const Command &cmd, Store &store)
    {

        switch (cmd.keyword)
        {
        case Keyword::set:
            store.set(cmd.args[0], cmd.args[1]);
            return "+OK";
        case Keyword::get:
            return Value_util::to_string(store.get(cmd.args[0]));
        case Keyword::num_keywords:
            break;
        }
        throw Error{Error_code::executor_not_implemented};
    }

}
