#include "lexer.h"
#include "../types/error.h"   // Error, Error_code
#include "../types/keyword.h" // Keyword, Keyword_util::from_string_optional
#include "../types/token.h"   // Token
#include "../types/value.h"   // Value

#include <charconv> // std::from_chars
#include <cstddef>  // std::size_t
#include <cstdint>  // int64_t
#include <optional>
#include <string>
#include <string_view>
#include <system_error> // std::errc
#include <utility>      // std::move
#include <vector>

namespace Lexer
{

    namespace
    {

        Token make_int64_token(std::string_view token)
        {
            std::string_view s{token.substr(1)}; // skip ':' (tokenise only sends tokens that start with ':')

            if (s.starts_with('+')) // allows an optional '+'
            {
                s.remove_prefix(1);

                if (s.starts_with('-')) // from_chars would accept the '-' in "+-1"
                {
                    throw Error{Error_code::lexer_malformed_integer, token};
                }
            }

            if (s.empty() || s == "-")
            {
                throw Error{Error_code::lexer_empty_integer, token};
            }

            int64_t n{};
            auto [ptr, ec]{std::from_chars(s.data(), s.data() + s.size(), n)};

            if (ec == std::errc::result_out_of_range)
            {
                throw Error{Error_code::lexer_integer_out_of_range, token};
            }
            if (ec != std::errc{} || ptr != s.data() + s.size())
            {
                throw Error{Error_code::lexer_malformed_integer, token};
            }

            return Value{n};
        }

        Token make_string_token(std::string_view s)
        {
            if (s.length() < 2)
            {
                throw Error{Error_code::lexer_empty_string};
            }
            s.remove_prefix(1); // removes '$'
            Value v{static_cast<std::string>(s)};
            return v;
        }

        Token make_keyword_token(std::string s)
        {

            std::optional<Keyword> result = Keyword_util::from_string_optional(s);
            if (!result.has_value())
            {
                throw Error{Error_code::lexer_unknown_keyword, s};
            }

            return result.value();
        }

        std::vector<std::string> split_string(std::string_view input)
        {
            constexpr std::string_view ws{" \t\r\n"};
            std::vector<std::string> result;

            std::size_t i{0};
            while (i < input.size())
            {
                if (ws.find(input[i]) != std::string_view::npos)
                {
                    ++i; // skip whitespace
                    continue;
                }

                if (input.substr(i, 2) == "$\"")
                {
                    std::string word{"$"}; // keep the type prefix, drop the quotes
                    i += 2;                // skip $"

                    while (true)
                    {
                        if (i == input.size())
                            throw Error{Error_code::lexer_unterminated_quote};

                        char c{input[i++]};
                        if (c == '"')
                            break; // closing quote

                        if (c == '\\' && i < input.size())
                            c = input[i++]; // take the escaped char literally

                        word += c;
                    }

                    result.push_back(std::move(word));
                }
                else
                {
                    std::size_t end{input.find_first_of(ws, i)};
                    result.emplace_back(input.substr(i, end - i));
                    i = end;
                }
            }

            return result;
        }
    }

    std::vector<Token> tokenise(std::string_view input)
    {
        std::vector<std::string> input_split = split_string(input);
        std::vector<Token> tokens{};

        // soon: each token is copied up to 3 times (this loop, make_keyword_token's by-value param, from_string_optional). Use const std::string & here and take std::string_view in the make_*_token helpers.
        for (std::string s : input_split)
        {
            switch (s[0])
            {
            case '$':
                tokens.push_back(make_string_token(s));
                break;
            case ':':
                tokens.push_back(make_int64_token(s));
                break;
            default:
                tokens.push_back(make_keyword_token(s));
            }
        }
        return tokens;
    }
}
