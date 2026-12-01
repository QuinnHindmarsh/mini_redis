#include "execute.h"
#include "../types/command.h" // Command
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

        // TODO: `default:` switches off -Wswitch, so adding a keyword compiles silently even when it is not handled here. Drop `default:` and put the throw after the switch.
        case Keyword::num_keywords:
            [[fallthrough]];
        default:
            throw("Case not implemented yet - execute.cpp");
        }
    }

}
