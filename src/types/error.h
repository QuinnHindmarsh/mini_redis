#pragma once

#include <stdexcept> // std::runtime_error
#include <string>
#include <string_view>
#include <utility> // std::unreachable

// Every error the project throws. docs/errors.md lists each code and its reason: keep the two in sync.
// No `default:` in the switches below, so -Wswitch flags any code added here but not given an id/reason.
// New codes go above `count`, which must stay the final entry.
enum class Error_code
{
    // Lexer
    lexer_malformed_integer,
    lexer_empty_integer,
    lexer_empty_string,
    lexer_unterminated_quote,
    lexer_unknown_keyword,

    // Parser
    parser_empty_command,
    parser_missing_keyword,
    parser_unexpected_keyword,
    parser_wrong_arg_count,

    // Executor
    executor_not_implemented,

    // Store
    store_value_not_integer,

    // Value
    value_out_of_range,
    value_malformed,

    // AOF reader
    aof_reader_malformed_line,

    // AOF writer
    aof_writer_write_failed,
    aof_writer_sync_failed,

    // Server
    server_socket_failed,
    server_setsockopt_failed,
    server_bind_failed,
    server_listen_failed,

    // Thread pool
    thread_pool_zero_workers,

    // Not a real code: the number of codes. Must stay last.
    count,
};

namespace Error_util
{
    // The code shown to users, e.g. "LEXER001"
    constexpr std::string_view id(Error_code code)
    {
        switch (code)
        {
        case Error_code::lexer_malformed_integer:
            return "LEXER001";
        case Error_code::lexer_empty_integer:
            return "LEXER003";
        case Error_code::lexer_empty_string:
            return "LEXER004";
        case Error_code::lexer_unterminated_quote:
            return "LEXER005";
        case Error_code::lexer_unknown_keyword:
            return "LEXER006";

        case Error_code::parser_empty_command:
            return "PARSER001";
        case Error_code::parser_missing_keyword:
            return "PARSER002";
        case Error_code::parser_unexpected_keyword:
            return "PARSER003";
        case Error_code::parser_wrong_arg_count:
            return "PARSER004";

        case Error_code::executor_not_implemented:
            return "EXECUTOR001";

        case Error_code::store_value_not_integer:
            return "STORE001";

        case Error_code::value_out_of_range:
            return "VALUE001";
        case Error_code::value_malformed:
            return "VALUE002";

        case Error_code::aof_reader_malformed_line:
            return "AOF001";

        case Error_code::aof_writer_write_failed:
            return "AOF002";
        case Error_code::aof_writer_sync_failed:
            return "AOF003";

        case Error_code::server_socket_failed:
            return "SERVER001";
        case Error_code::server_setsockopt_failed:
            return "SERVER002";
        case Error_code::server_bind_failed:
            return "SERVER003";
        case Error_code::server_listen_failed:
            return "SERVER004";

        case Error_code::thread_pool_zero_workers:
            return "THREAD001";

        case Error_code::count:
            break; // not a real code
        }
        std::unreachable();
    }

    constexpr std::string_view reason(Error_code code)
    {
        switch (code)
        {
        case Error_code::lexer_malformed_integer:
            return "Integer is not of the form (+|-)?[0-9]+";
        case Error_code::lexer_empty_integer:
            return "Integer has no digits";
        case Error_code::lexer_empty_string:
            return "String is empty";
        case Error_code::lexer_unterminated_quote:
            return "Quoted string has no closing quote";
        case Error_code::lexer_unknown_keyword:
            return "Unknown keyword";

        case Error_code::parser_empty_command:
            return "Command is empty";
        case Error_code::parser_missing_keyword:
            return "Command does not start with a keyword";
        case Error_code::parser_unexpected_keyword:
            return "Keyword found where an argument was expected";
        case Error_code::parser_wrong_arg_count:
            return "Wrong number of arguments for this keyword";

        case Error_code::executor_not_implemented:
            return "Keyword is not implemented yet";

        case Error_code::store_value_not_integer:
            return "Value is not an integer";

        case Error_code::value_out_of_range:
            return "Integer does not fit in a signed 64 bit integer";
        case Error_code::value_malformed:
            return "Text is not a value of the form :int or $\"string\"";

        case Error_code::aof_reader_malformed_line:
            return "AOF line is not of the form <key> <value_or_null>";

        case Error_code::aof_writer_write_failed:
            return "Could not write to the AOF file";
        case Error_code::aof_writer_sync_failed:
            return "Could not sync the AOF file to disk";

        case Error_code::server_socket_failed:
            return "Could not create the listening socket";
        case Error_code::server_setsockopt_failed:
            return "Could not set the listening socket's options";
        case Error_code::server_bind_failed:
            return "Could not bind the listening socket to the port";
        case Error_code::server_listen_failed:
            return "Could not start listening on the socket";

        case Error_code::thread_pool_zero_workers:
            return "The thread pool must contain at least 1 worker";

        case Error_code::count:
            break; // not a real code
        }
        std::unreachable();
    }
}

// The one exception type the project throws. Catch it by const reference: catch (const Error &e).
// Inherits from std::runtime_error so what() works and a catch (const std::exception &) still catches it.
class Error : public std::runtime_error
{
public:
    // detail is optional extra context (e.g. the offending token), appended to what()
    explicit Error(Error_code code, std::string_view detail = {})
        : std::runtime_error(build_message(code, detail)), m_code(code)
    {
    }

    Error_code code() const noexcept { return m_code; }

private:
    Error_code m_code;

    // what() looks like "LEXER006 Unknown keyword: GETS"
    static std::string build_message(Error_code code, std::string_view detail)
    {
        std::string message{Error_util::id(code)};
        message += ' ';
        message += Error_util::reason(code);
        if (!detail.empty())
        {
            message += ": ";
            message += detail;
        }
        return message;
    }
};
