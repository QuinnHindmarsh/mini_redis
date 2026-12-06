# Error codes

Every error the server throws is an `Error` (`src/types/error.h`) carrying an `Error_code`.
Codes are `AREA` + a three digit number, numbered from 001 within each area.

- The client sees: `-ERR <CODE> <reason>[: <detail>]`, e.g. `-ERR LEXER006 Unknown keyword: GETS`
- Detail is optional context: the offending token for most lexer errors, the OS error text for server errors.
- Adding a code: add it to `Error_code` (above `count`, which must stay last), to both switches in `Error_util` (the compiler warns if you miss one), and to this file.
- Never renumber or reuse a code; retire it instead, so old logs still mean the same thing.

## Lexer (`src/protocol/lexer.cpp`)

| Code | Enum | Reason | Example input |
|------|------|--------|---------------|
| LEXER001 | `lexer_malformed_integer` | Integer is not of the form (+\|-)?[0-9]+ | `:abc`, `:1.5`, `:++4`, `:+-1`, `:1$a` |
| LEXER002 | (retired) | replaced by VALUE001 | none |
| LEXER003 | `lexer_empty_integer` | Integer has no digits | `:`, `:+`, `:-` |
| LEXER004 | `lexer_empty_string` | String is empty | `$`, `$""` |
| LEXER005 | `lexer_unterminated_quote` | Quoted string has no closing quote | `$"abc`, `$"abc\"` |
| LEXER006 | `lexer_unknown_keyword` | Unknown keyword | `GETS`, `abc`, `123`, `GET$abc`, `$"abc"def` |

## Parser (`src/protocol/parser.cpp`)

| Code | Enum | Reason | Example input |
|------|------|--------|---------------|
| PARSER001 | `parser_empty_command` | Command is empty | (empty line), whitespace only |
| PARSER002 | `parser_missing_keyword` | Command does not start with a keyword | `:10 $a` |
| PARSER003 | `parser_unexpected_keyword` | Keyword found where an argument was expected | `GET SET :10`, `SET $"a"GET $b` |
| PARSER004 | `parser_wrong_arg_count` | Wrong number of arguments for this keyword | `GET`, `GET $a :1`, `SET $3` |

PARSER003 is checked before PARSER004, so `GET SET :10` is PARSER003 even though the argument count is also wrong.

## Executor (`src/store/execute.cpp`)

| Code | Enum | Reason | Example input |
|------|------|--------|---------------|
| EXECUTOR001 | `executor_not_implemented` | Keyword is not implemented yet | none: every keyword the lexer accepts is implemented; this guards new ones |

## Store (`src/store/store.cpp`)

Thrown by `Store::incr`/`Store::decr`. The detail is the key, and the stored value is left unchanged.

| Code | Enum | Reason | Example input |
|------|------|--------|---------------|
| STORE001 | `store_value_not_integer` | Value is not an integer | `SET :4 $4` then `INCR :4` |

## Value

Value errors are about the value itself, so any stage can throw them: today `src/protocol/lexer.cpp` for integer literals, `src/store/store.cpp` for INCR/DECR, and `Value_util::of_string` (`src/types/value.h`) for values read back from the AOF. The detail is the offending token (lexer, of_string) or the key (INCR/DECR).

| Code | Enum | Reason | Example input |
|------|------|--------|---------------|
| VALUE001 | `value_out_of_range` | Integer does not fit in a signed 64 bit integer | `:9223372036854775808`, `:-9223372036854775809`, `SET $a :9223372036854775807` then `INCR $a`, `SET $a :-9223372036854775808` then `DECR $a` |
| VALUE002 | `value_malformed` | Text is not a value of the form :int or $"string" | `of_string` only: `$abc` (unquoted), `$""`, `$"a"b"`, `$"\n"`, `:`, `:+1`, `_` |

## AOF reader (`src/flush/aof_reader.cpp`)

Thrown by `Aof_reader::to_commands` on startup, never sent to a client. The detail is `<path>:<line number>`, then the original error's text if one caused it (e.g. a VALUE002).

| Code | Enum | Reason | Example line |
|------|------|--------|--------------|
| AOF001 | `aof_reader_malformed_line` | AOF line is not of the form <key> <value_or_null> | (empty line), `$"a"`, `$"a":1`, `$"a" $b`, a last line cut off mid write |

## AOF writer (`src/flush/aof_writer.cpp`)

Thrown on the writer thread, never sent to a client. Nothing catches them yet, so the process terminates. The detail is the OS's text for `errno`.

| Code | Enum | Reason | Typical cause |
|------|------|--------|---------------|
| AOF002 | `aof_writer_write_failed` | Could not write to the AOF file | disk full ("No space left on device"), the file failed to open so the fd is -1 ("Bad file descriptor") |
| AOF003 | `aof_writer_sync_failed` | Could not sync the AOF file to disk | disk I/O error ("Input/output error") |

## Server (`src/net/server.cpp`)

Thrown while starting up, never sent to a client. The detail is the OS's text for `errno`.

| Code | Enum | Reason | Typical cause |
|------|------|--------|---------------|
| SERVER001 | `server_socket_failed` | Could not create the listening socket | process is out of file descriptors |
| SERVER002 | `server_setsockopt_failed` | Could not set the listening socket's options | invalid option (a code bug) |
| SERVER003 | `server_bind_failed` | Could not bind the listening socket to the port | port already in use ("Address already in use") |
| SERVER004 | `server_listen_failed` | Could not start listening on the socket | rare; socket in a bad state |

## Thread pool (`src/net/thread_pool.cpp`)

Thrown by the `Thread_pool` constructor, never sent to a client.

| Code | Enum | Reason | Typical cause |
|------|------|--------|---------------|
| THREAD001 | `thread_pool_zero_workers` | The thread pool must contain at least 1 worker | `Thread_pool{0}` (a code bug; `thread_count` is a `std::size_t`, so negative values can't be passed) |
