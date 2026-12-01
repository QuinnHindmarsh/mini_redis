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
### Understanding the basics of sockets: 
#### Completed:
- Single-client blocking PING/PONG server works (tested with nc).
- Client successfully interacts with the ping/pong server

### Getting a worker set/get to work end to end, ignoring concurrency and AOF writer
#### Completed
- Initial headers for each file.
- Initial implementations for:
    - [ ] main.cpp 
    - [x] server.cpp
    - [ ] thread_pool.cpp
    - [x] lexer.cpp
    - [x] parser.cpp
    - [x] execute.cpp
    - [x] store.cpp 
- error handling will be dealt with after the basics work.

## code structure 
```
mini_redis/
├── .gitignore
├── readme.md
└── src/
    ├── core/
    │   └── main.cpp
    ├── learning-sockets/ - Made for learning purposes. May reuse part of the client for benchmarking later.
    │   ├── mock_client.cpp
    │   └── mock_server.cpp
    ├── net/ - Directly dealing with the client
    │   ├── server.cpp
    │   ├── server.h
    │   └── thread_pool.h
    ├── protocol/ - Structure/syntax of the commands
    │   ├── lexer.cpp
    │   ├── lexer.h
    │   ├── parser.cpp
    │   └── parser.h
    ├── store/ - Responsible for the main in-memory storage
    │   ├── execute.cpp
    │   ├── execute.h
    │   ├── store.cpp
    │   └── store.h
    └── types/ - Custom types used throughout the project.
        ├── command.h
        ├── keyword.h
        ├── token.h
        └── value.h
```


## General design decisions
- For a key to be a multi-word string, quotes must be used, e.g. `SET $"key name" value`. The quotes themselves are not considered part of the key.
- Keys are typed, $1 and :1 are different keys.
- Keywords are not case sensitive. Values are.
    - i.e.GET abc = get abc
    - GET ABC != GET abc
- Empty strings are not accepted
    - i.e. " $", " $"" " (qouted string with no spaces) but not "$" " " (qouted string containing 1 space)  
- Empty integers are not accepted
    - i.e. :

## Planned parts

### 0. Client
- A program that opens a TCP connection with the server and sends requests.
- Many clients can be connected at once.
- Used for benchmarking/testing purposes.

### 1. Server
- Listens to clients through sockets.
- Accepts connections from clients, reads requests, sends back replies.
- When a client connects, the connection is sent to the thread pool as a job.

### 2. Thread pool
- Pool of worker threads which take jobs from a queue. Initially a fixed size of 12.
- One job = one client connection. The worker reads a request, executes it and replies, in a loop, until the client disconnects. This keeps each client's replies in order.
- Limitation: at most 12 clients can be served at once; further connections wait in the queue.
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

## Stretch goals
- Consistent/circular hashing to dynamically adjust the number of shards.
- Develop and use my own lock-free job queue for the thread pool.
- Change jobs from one per connection to one per request, so more than 12 clients can be served at once. This needs per-connection ordering, since two requests from the same client could run on different workers and reply out of order.
- Integrate my own hashmap (github.com/QuinnHindmarsh/custom_data_structures/tree/main/hashmap/open_map)
- Support for more types.
