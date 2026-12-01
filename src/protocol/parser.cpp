#include "parser.h"
#include "../types/command.h" // Command
#include "../types/keyword.h" // Keyword, Keyword_util::arg_count
#include "../types/token.h"   // Token
#include "../types/value.h"   // Value

#include <cstddef> // std::size_t
#include <span>
#include <utility> // std::to_underlying
#include <variant> // std::holds_alternative, std::get

namespace Parser
{
    namespace
    {

        void correct_structure(std::span<const Token> tokens)
        {
            if (tokens.size() == 0)
            {
                throw("Parser error");
            }

            if (!std::holds_alternative<Keyword>(tokens[0]))
            {
                throw("Parser error");
            }

            for (size_t i = 1; i < tokens.size(); ++i)
            {
                if (!std::holds_alternative<Value>(tokens[i]))
                {
                    throw("Parser error");
                }
            }
        }

        void confirm_num_args(std::span<const Token> tokens, size_t n)
        {
            if (tokens.size() - 1 != n)
            {
                throw("Parser error");
            }
        }

    }

    Command parse(std::span<const Token> tokens)
    {

        correct_structure(tokens);

        Command cmd{};
        // TODO: unqualified get only compiles because of ADL; write std::get, as on the push_back line below.
        cmd.keyword = get<Keyword>(tokens[0]);
        size_t num_args = Keyword_util::arg_count[std::to_underlying(cmd.keyword)];

        confirm_num_args(tokens, num_args);

        for (size_t i{1}; i < tokens.size(); ++i)
        {
            cmd.args.push_back(std::get<Value>(tokens[i]));
        }

        return cmd;
    }
}
