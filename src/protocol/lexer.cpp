#include "lexer.h"
#include "../types/token.h"

#include <vector>
#include <cctype>
#include <ranges>
#include <string_view>
#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>

namespace Lexer
{

    namespace
    {

        bool is_digit(char c)
        {
            return std::isdigit(static_cast<unsigned char>(c) != 0);
        }

        Token make_int64_token(std::string_view s)
        {
            int64_t cur_num{};
            bool positive{true};
            for (char c : s)
            {
                if (c == '-' && cur_num == 0)
                {
                    positive = !positive;
                    continue;
                }
                if (!is_digit(c))
                {
                    throw("lexer error");
                }

                int digit = c - '0';

                if (positive)
                {
                    if (cur_num > (std::numeric_limits<int64_t>::max() - digit) / 10)
                    {
                        throw("lexer error");
                    }
                }
                else
                {
                    if (cur_num < (std::numeric_limits<int64_t>::min() + digit) / 10)
                    {
                        throw("lexer error");
                    }
                }
                cur_num *= 10;
                cur_num += digit;
            }

            Value v{positive ? cur_num : -cur_num};
            return v;
        }

        Token make_string_token(std::string_view s)
        {
            if (s.length() < 2)
            {
                throw("lexer error");
            }
            s.remove_prefix(1); // "remove $"
            if (s[1] == '"')
            {
                s.remove_prefix(1); // remove opening qoutes;
                s.remove_suffix(1); // remove closeing qoutes
            }
            Value v{static_cast<std::string>(s)};
            return v;
        }

        Token make_keyword_token(std::string_view s)
        {
            std::string new_s{s};
            std::optional<Keyword> result = Keyword_util::from_string_optional(new_s);
            if (!result.has_value())
            {
                throw("lexer error");
            }

            return result.value();
        }

        std::vector<std::string_view> split_string(std::string_view input)
        {
            constexpr std::string_view ws{" \t\r\n"};
            std::vector<std::string_view> result;

            std::size_t i{0};
            while (i < input.size())
            {
                if (ws.find(input[i]) != std::string_view::npos)
                {
                    ++i; // skip whitespace
                    continue;
                }

                std::size_t end{};

                if (input[i] == '"')
                {
                    end = input.find('"', i + 1);
                    if (end == std::string_view::npos)
                        throw std::runtime_error("lexer error: unterminated quote");

                    result.push_back(input.substr(i + 1, end - i - 1));
                    ++end; // skip closing quote
                }
                else
                {
                    end = input.find_first_of(ws, i);
                    result.push_back(input.substr(i, end - i));
                }

                i = end;
            }

            return result;
        }

    }

    // TODO: handle multi word strings
    std::vector<Token> tokensise(std::string_view input)
    {
        std::vector<std::string_view> input_split = split_string(input);
        std::vector<Token> tokens{};

        for (std::string_view s : input_split)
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
