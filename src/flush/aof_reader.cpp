#include "aof_reader.h"
#include "../types/command.h" // Command
#include "../types/error.h"   // Error, Error_code
#include "../types/keyword.h" // Keyword
#include "../types/value.h"   // Value_util::of_string

#include <cstddef>    // std::size_t
#include <cstdio>     // std::fprintf
#include <filesystem> // std::filesystem::path, std::filesystem::exists
#include <fstream>    // std::ifstream
#include <string>     // std::string, std::getline, std::to_string
#include <string_view>
#include <vector>

namespace Aof_reader
{
    // Private
    namespace
    {
        // Each line is "<key> <value_or_null>" (see aof_writer_overview.md).
        // "<key> _" was a DEL; any other value was a SET (INCR/DECR are logged as a SET of the result).
        // Throws on any line the writer couldn't have produced.
        Command line_to_command(std::string_view line)
        {
            // The key ends at the first space, unless it is a quoted string, which can contain spaces.
            std::size_t key_end{line.find(' ')};
            if (line.starts_with("$\""))
            {
                key_end = std::string_view::npos;
                for (std::size_t i{2}; i < line.size(); ++i)
                {
                    if (line[i] == '\\')
                    {
                        ++i; // skip the escaped char; of_string checks it is valid
                    }
                    else if (line[i] == '"')
                    {
                        key_end = i + 1;
                        break;
                    }
                }
            }

            if (key_end >= line.size() || line[key_end] != ' ')
            {
                throw Error{Error_code::aof_reader_malformed_line}; // to_commands adds the line and location
            }

            const std::string_view key{line.substr(0, key_end)};
            const std::string_view value{line.substr(key_end + 1)};

            // Null can't be a Value, so check for it before converting.
            if (value == "_")
            {
                return Command{Keyword::del, {Value_util::of_string(key)}};
            }
            return Command{Keyword::set, {Value_util::of_string(key), Value_util::of_string(value)}};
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

            // Rethrow with the location, so a bad log says where to look.
            // Keep the cause: the line itself for a bad layout, or the inner error (e.g. VALUE002) for a bad value.
            try
            {
                commands.push_back(line_to_command(line));
            }
            catch (const Error &e)
            {
                const std::string cause{e.code() == Error_code::aof_reader_malformed_line ? line : std::string{e.what()}};
                throw Error{Error_code::aof_reader_malformed_line,
                            path.string() + ':' + std::to_string(line_num) + ": " + cause};
            }
        }

        return commands;
    }
}
