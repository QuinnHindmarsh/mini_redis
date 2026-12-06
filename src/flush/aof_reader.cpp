#include "aof_reader.h"
#include "../protocol/lexer.h"  // Lexer::tokenise
#include "../protocol/parser.h" // Parser::parse
#include "../types/command.h"   // Command
#include "../types/error.h"     // Error
#include "../types/keyword.h"   // Keyword
#include "../types/token.h"     // Token

#include <cstddef>    // std::size_t
#include <cstdio>     // std::fprintf
#include <filesystem> // std::filesystem::path, std::filesystem::exists
#include <fstream>    // std::ifstream
#include <string>     // std::string, std::getline
#include <string_view>
#include <vector>

namespace Aof_reader
{
    // Private
    namespace
    {
        // Each line is "<key> <value_or_null>" (see aof_writer_overview.md).
        // "<key> _" was a DEL; any other value was a SET (INCR/DECR are logged as a SET of the result).
        Command line_to_command(std::string_view line)
        {
            // The writer always quotes strings, so an unquoted trailing _ can only be the null marker.
            constexpr std::string_view null_suffix{" _"};
            const bool is_del{line.ends_with(null_suffix)};
            if (is_del)
            {
                line.remove_suffix(null_suffix.size());
            }

            // Reuse the request pipeline: lex the values, put the keyword in front, let the parser check arg counts.
            std::vector<Token> tokens{Lexer::tokenise(line)};
            tokens.insert(tokens.begin(), Token{is_del ? Keyword::del : Keyword::set});
            return Parser::parse(tokens);
        }
    }

    // Public
    std::vector<Command> to_commands(const std::filesystem::path &path)
    {
        std::vector<Command> commands{};

        // No AOF yet means nothing has been written: an empty store, not an error.
        if (!std::filesystem::exists(path))
        {
            return commands;
        }

        std::ifstream file{path};
        if (!file)
        {
            std::fprintf(stderr, "Aof_reader: could not open %s\n", path.c_str());
            return commands;
        }

        std::string line{};
        std::size_t line_num{0};
        while (std::getline(file, line))
        {
            ++line_num;
            if (line.empty())
            {
                continue;
            }

            // A crash mid write() can leave a truncated final line. Skip bad lines rather than refuse to start.
            try
            {
                commands.push_back(line_to_command(line));
            }
            catch (const Error &e)
            {
                std::fprintf(stderr, "Aof_reader: %s:%zu skipped: %s\n", path.c_str(), line_num, e.what());
            }
        }

        return commands;
    }
}
