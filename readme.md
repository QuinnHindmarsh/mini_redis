# Mini Redis

## Overview
- In-memory key-value database server.
- Programs can connect over TCP.
- All programs share one set of key-value pairs.
- Initially planning on only supporting integers and strings.
- Commands are received and sent as strings.
- Clients and server both use ':' to indicate a value is an integer and '$' for a string.
- In its replies the server uses '+' to indicate a keyword, '-' an error and '_' as null.

## Progress/current state

### TODO: 
- [ ] Add the AOF writer 


### Understanding the basics of sockets: 
#### Completed: 29/11
- Single-client blocking PING/PONG server works (tested with nc).
- Client successfully interacts with the ping/pong server.

### Getting a worker set/get to work end to end, ignoring concurrency and AOF writer
#### Completed: 1/12
- Set/Get both work end to end over sockets.

### Implement remaining keywords - Completed 2/12
- All planned commands implemented - However still no support for AOF writer or concurrency. 
- [X] PING
- [X] DEL
- [X] EXISTS
- [X] TYPE
- [X] INCR
- [X] DECR

### Add concurrency - Completed 5/12
- [X] Implement thread_pool - 2/12
- [X] Integrate thread_pool - works with single thread - 2/12
- [X] Fragment map so multiple threads can access the map simultaneously - 5/12
- [x] Check it supports multiple clients simultaneously - 2/12

### AOF writer
- [x] Make design decisions/write docs. - 5/12
    - [x] High level structure
    - [x] What to log/format to log. 
    - [x] Flush policy 
- [x] Design AOF writer's interface (writing only) - 5/12
- [x] Integrate interface to store - 5/12 
- [x] Implement AOF writer (writing only)  - 6/12
- [x] Test AOF writer - 6/12
- [x] Decide how to restore on startup - 6/12
- [ ] Implement AOF reader
- [ ] Auto restore on startup
- [X] AOF reader tests - 6/12

## Code structure 
```
mini_redis/
├── .gitignore
├── readme.md
├── docs/
│   ├── dev_notes.md - How to work in this codebase, e.g. the steps for adding a keyword
│   └── errors.md - Every error code (LEXER001 etc.) and what it means
├── logs/ - Gitignored, created at runtime
│   ├── e2e_tests.aof - AOF written by server_e2e_test.cpp, emptied at the start of each run
│   └── operations.aof - The real AOF the server appends every write to
├── src/
│   ├── core/
│   │   ├── config.h - Compile-time settings (port, threads, shards, line limits)
│   │   └── main.cpp - Starts the server and reports startup errors. Will later handle safe shutdown (via Server::stop()).
│   ├── flush/ - Persisting writes to disk
│   │   ├── aof_reader.cpp
│   │   ├── aof_reader.h
│   │   ├── aof_reader_overview.md
│   │   ├── aof_writer.cpp - Background thread that drains the per-shard queues into logs/operations.aof
│   │   ├── aof_writer.h
│   │   └── aof_writer_overview.md - AOF writer design: queues, flush policy, durability, log format
│   ├── learning-sockets/ - Made for learning purposes. May reuse part of the client for benchmarking later.
│   │   ├── mock_client.cpp
│   │   └── mock_server.cpp
│   ├── net/ - Directly dealing with the client
│   │   ├── handle_client.cpp - Per-client loop: reads lines, runs each one, sends the reply. Contains some private helpers 
│   │   ├── handle_client.h
│   │   ├── server.cpp - Sets up the listening socket, accepts clients, and stop() disconnects them all for a clean shutdown
│   │   ├── server.h
│   │   ├── thread_pool.cpp - Worker threads that take jobs from a queue, each client is managed by 1 thread
│   │   └── thread_pool.h
│   ├── protocol/ - Structure/syntax of the commands
│   │   ├── lexer.cpp - Converts the CLI input to a list of tokens.
│   │   ├── lexer.h
│   │   ├── parser.cpp - Parses the list of tokens, ensures it follows the (basic) grammar rules (exactly 1 keyword, argument count matches keyword). Returns a valid command. 
│   │   └── parser.h
│   ├── store/ - Responsible for the main in-memory storage
│   │   ├── execute.cpp - Takes in a command/store, runs the command and formats the output
│   │   ├── execute.h
│   │   ├── store.cpp - Sharded hashmap that contains the actual key/value pairs.
│   │   └── store.h
│   └── types/ - Custom types used throughout the project.
│       ├── command.h 
│       ├── error.h - Error (the one exception type) and Error_code
│       ├── fd.h - Fd: owns a file descriptor and closes it when destroyed (RAII)
│       ├── keyword.h
│       ├── token.h
│       └── value.h
└── tests/ - GoogleTest unit tests, built with all of src/ except core/main.cpp
    ├── aof_reader_test.cpp
    ├── aof_round_trip_test.cpp - Store A -> AOF writer -> AOF reader -> store B, then compares
    ├── aof_writer_test.cpp
    ├── error_test.cpp
    ├── execute_test.cpp
    ├── expect_error.h - EXPECT_ERROR(statement, code): checks the exact error code
    ├── fd_test.cpp
    ├── lexer_test.cpp
    ├── parser_test.cpp
    ├── pipeline_test.cpp - Lexer -> parser -> executor end to end, without sockets
    ├── server_e2e_test.cpp - Real server (on a free port the OS picks) with real client sockets: framing, multiple clients, shared keys, line limit, clean shutdown
    ├── store_test.cpp
    ├── temp_aof.h - Temp_aof: a per-test AOF file in the temp directory, so tests never write to logs/operations.aof
    ├── thread_pool_test.cpp
    └── value_test.cpp
```


## General design decisions
- Keys are typed, $1 and :1 are different keys.
- Order of commands does matter - Keyword must be first and arguments have a dedicated order
- Requests are newline-terminated: one command per line. A raw '\n' always ends a command, even inside quotes.
    - The server strips the '\n' before lexing, so the lexer and parser never see one.
    - Replies are also one per line, ending in '\n'.
- Max request line is 16 KiB. A longer line with no '\n' gets -ERR (CLIENT001) and the connection is closed.
- If a client disconnects partway through a line (bytes with no '\n' yet), those bytes are dropped and never run.

## Planned parts

### 0. Client
- A program that opens a TCP connection with the server and sends requests.
- Many clients can be connected at once.
- Used for benchmarking/testing purposes.

### 1. Server
- Listens to clients through sockets.
- Accepts connections from clients, reads requests, sends back replies.
- When a client connects, the connection is sent to the thread pool as a job.
- stop() stops accepting and disconnects every client (including ones still waiting in the pool's queue). run() then returns once every client job has finished, so the server, pool and store can be destroyed in that order.

### 2. Thread pool
- Pool of worker threads which take jobs from a queue. Fixed size, set by Config::THREAD_COUNT (currently 16).
- One job = one client connection. The worker reads a request, executes it and replies, in a loop, until the client disconnects. This keeps each client's replies in order.
- Limitation: at most THREAD_COUNT clients can be served at once; further connections wait in the queue.
- While there are jobs in the queue, workers are woken when possible. Each worker will live for the whole duration of the job.
- Once a job is completed, it will take a new job from the queue if one exists, else it will sleep.
- Single producer, multiple consumers (SPMC) pattern.

### 3. Tokeniser/Parser
- Tokenises the raw string received from the client, finds the tokens it contains and their matching lexemes. 
- Parses the token list to ensure it conforms to the grammar rules (including type checking).

### 4. Execute
- Receives a command from the parser, interacts with the store to complete it.
- Requests an operation from the store, then passes the result to the server.

### 5. Store
- Map containing the data, split into 32 shards, each with its own lock.
- Each shard owns its own SPSC (single producer, single consumer) queue for the AOF writer. While a thread holds the shard lock, it adds a job to the SPSC queue, as this ensures consistent ordering.

### 6. AOF writer (Append Only File writer)
- Records write operations for logging/recovery purposes.
- One AOF writer consumes from all 32 shards' SPSC queues.

## Planned API

### PING -> +PONG
- Used to establish/confirm connection with the server.
- Takes no arguments.

### SET key value -> +OK
- If 'key' exists, it overwrites its value with 'value'.
- If 'key' does not exist, it creates it with the value 'value'.
- Type is not looked at when overwriting; a key with a string value can be replaced with an int.
- If value starts with ':' it is treated as an int; if it starts with '$' it is treated as a string.

### GET key -> :1 for an int, $hello for a string, _ if missing

### DEL key -> :1 if it existed, else :0

### EXISTS key -> :1 or :0

### TYPE key -> +int, +string, or _ if missing

### INCR key -> :new_value, -ERR
- Increments the value of 'key' by one if it exists and the value is numeric.
- If no key exists, creates a key with the value of 1.
- If the value of key is non-numeric it returns -ERR.
- If it would overflow, returns -ERR.

### DECR key -> :new_value, -ERR
- Decrements the value of 'key' by one if it exists and the value is numeric.
- If no key exists, creates a key with the value of -1.
- If the value of key is non-numeric it returns -ERR.
- If it would overflow, returns -ERR.

### API clarification
- All commands can return -ERR if the number of arguments is incorrect or a type does not match.
- e.g. `GET :abc` or `SET $abc`

## Example use
```c++
ping()                          // +PONG
set(":1", "$abc")               // +OK
set(":1", ":1")                 // +OK
set("$a", "$2")                 // +OK
set("$\"multiple words\"", ":3") // +OK

get(":1")    // :1
get("$a")    // $2
get("$abc")  // _

del("$ABC")  // :0
del("$a")    // :1

exists("$a") // :0
exists(":1") // :1

type(":1")   // +int
type("$a")   // _
type("$\"multiple words\"") 

set(":2", ":2") // +OK
incr(":2")   // :3
incr(":3")   // :1
set(":4", "$4") // +OK
incr(":4")   // -ERR

decr("$a")   // :-1
decr(":2")   // :2

set("$3")        // -ERR
set("$a", ":abc") // -ERR
get("$a", ":abc") // -ERR

```

## Lexer/grammar explanation 
### Keywords are not case sensitive, values are
- e.g. GET $abc = get $abc
- GET $ABC != GET $abc

### Multi-word strings (i.e. quoted strings)
- For a value to be a multi-word string, quotes must be used.
- Any string where the first character after the first $ is a quote is considered a quoted string.
- e.g. `SET $"key name" value`
- The quotes themselves are not considered part of the key.

#### Escape chars
- Can only be used inside quoted strings.
- \" is a quote and \\ is a backslash.
    - This allows you to use quote literals inside strings. 
    - $"\"Hello World\" - Me" becomes "Hello World" - Me 
- \n is not supported currently. This ends the command even inside quotes.
- Any other char following a backslash just becomes its literal, e.g. "\a" becomes "a"
- Outside of a quoted string every char/digit is treated as the char literal

### Empty inputs
- An empty input is a parser error. 
- An empty string or integer is a lexer error.
    - Not accepted:
        - $
        - $"" (quoted string with no spaces) 
        - :
        - :+
        - :-
    - Accepted: 
        - $" " (quoted string containing 1 space)  
        - :0 

### Whitespace
- \t, \r and " " (space) are all valid whitespace. Any nonzero amount of whitespace acts as a delimiter and separates tokens, unless it is inside quotes.
    - e.g. SET \t \r :5      :6
    - is passed as SET, 5, 6. 
- \n is not whitespace: it ends the command (see General design decisions).
- \r is whitespace so clients that end lines with \r\n (e.g. telnet) work: the server strips the \n and the lexer skips the \r.
- With quoted strings, tokens can be delimited without whitespace. 
    - $"abc"$def -> abc, def
    - $"abc":1 -> abc, 1
    - $"abc"get -> abc, KEYWORD_GET
    - $"abc"def -> throws, def is not a keyword


### Misc
- Type indicators can be used inside strings with no escape 
    - $$a -> $a
    - $:a -> :a
- The Lexer throws an error on numeric overflow/underflow (VALUE001). 
- 64-bit signed integers are used -9223372036854775808 -> 9223372036854775807
- Integers are of the form of (+|-)?[0-9]+. Leading zeros are dropped
    - Valid: 
        - +511, -521, 5333
        - +0, -0, 0
        - 00000010
        - -9223372036854775808
        - 9223372036854775807
    - Invalid: 
        - ++4, --4, +-4
        - 5.10
        - 5+4, 5 + 4
        - -9223372036854775809 (underflow)
        - 9223372036854775808 (overflow)
- Keywords can be used as values
    - $set, $"get" are valid -> however this is bad practice

#### lexer vs parser errors
- types/overflow/format  -> lexer error
    - :10a, :9223372036854775808, :++4
    - overflow is a Value error (VALUE001), still detected by the lexer
- Empty value -> lexer error
    - :, $, $""
- No tokens in input -> parser error
    - entirety of input is whitespace 
- Incorrectly spelt keywords -> Lexer error
    - dicr, se t
- Wrong amount of arguments -> Parser
    - Get $abc $Def
    - Get
    - Set :10
- Multiple keywords -> Parser
    - Get Set :10 :11 :12
- No keywords -> parser
    - :10 $a
- Overflow/underflow with INCR/DECR -> Value error (VALUE001), thrown by Store::incr/decr
- Incorrect types with INCR/DECR -> Store error (STORE001), thrown by Store::incr/decr
    - Both are checked in the store so the check and the write happen under the store's lock

## Stretch goals
- Develop and use my own lock-free job queue.
- Lock-free map. Or:
    - semaphores to allow as many readers at once
    - Integrate my own hashmap (github.com/QuinnHindmarsh/custom_data_structures/tree/main/hashmap/open_map)
    - Consistent/circular hashing to dynamically adjust the number of shards.
- I like the idea of doing a lock-free queue, then those for the map. As then I get to implement lock-free data structures + circular hashing.

- Pipe operator (pipe get into set, etc.)
- Full logging
