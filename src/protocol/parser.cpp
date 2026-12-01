#include "parser.h"
#include "../types/command.h" // Command
#include "../types/error.h"   // Error, Error_code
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
            // TODO: tokens.empty() says the intent directly
            if (tokens.size() == 0)
            {
                throw Error{Error_code::parser_empty_command};
            }

            if (!std::holds_alternative<Keyword>(tokens[0]))
            {
                throw Error{Error_code::parser_missing_keyword};
            }

            for (std::size_t i = 1; i < tokens.size(); ++i)
            {
                if (!std::holds_alternative<Value>(tokens[i]))
                {
                    throw Error{Error_code::parser_unexpected_keyword};
                }
            }
        }

        void confirm_num_args(std::span<const Token> tokens, std::size_t n)
        {
            if (tokens.size() - 1 != n)
            {
                throw Error{Error_code::parser_wrong_arg_count};
            }
        }

    }

    Command parse(std::span<const Token> tokens)
    {

        correct_structure(tokens);

        Command cmd{};
        cmd.keyword = std::get<Keyword>(tokens[0]);
        std::size_t num_args = Keyword_util::arg_count[std::to_underlying(cmd.keyword)];

        confirm_num_args(tokens, num_args);

        for (std::size_t i{1}; i < tokens.size(); ++i)
        {
            cmd.args.push_back(std::get<Value>(tokens[i]));
        }

        return cmd;
    }
}
