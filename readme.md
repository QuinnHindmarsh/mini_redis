# Mini Redis 

## Overview:
- In memory key-value database server.
- Programs can connect over TCP.
- All programs share one set of key-value pairs.
- Initally planning on only supporting integers and strings. 
- Commands are recived and sent as strings. 
- Clients/server both use ':' to indicate a value is a integer and '$' for string
- In its replies the server uses '+' to indicate a keyword, '-' an error and '_' as null.
- For a key to be a multi word string qoutes must be used. e.g. SET $"key name" value. The qoutes themselves are not considered part of the key.

## Progress/current state

## Planned parts:

### 0. Client 
- A program that opens a TCP connection with the server and sends requests
- Many clients can be connected at once
- Used for benchmarking/testing purposes.

### 1. Server
- Listens to clients through sockets
- Accepts connnections from clients, reads requests, sends back replies.
- When a request is recived, it sends it to a thread pool 

### 2. threadpool
- Pool of worker threads which take jobs from a queue. Initally a fixed amount 12. 
- While there are jobs in the queue, workers are woken when possible. Each worker will live for the whole duration of the job. 
- Once a job is completed, it will take a new job from the queue if one exists, else it will sleep. 
- Single producer, multiple consumers (SPMC) patten. 

### 3. Tokeniser/Parser
- Tokenises the raw string recived by the client, finds the tokens it contains and there matching lexims. If N tokens are expected, the Nth token is all charathers from the n-1th token to the end of the line.
- e.g. "SET 5 ABC SET 10 DEF" would treat "ABC SET 10 DEF" as one token. 
- e.g. "GET multiple words" would treat "multiple words" as one token. 
- Parses the token list to ensure it confirms with the grammer rules (including type checking).



### 4. execute
- Recives a command from the parser, interacts with the storage to complete it.
- Requests an operation from store, then passes this to the server. 

### 5. store
- Map containg the data, split into 32 shards. Each with there own lock. 
- Each shard owns its own SPSC (single producer, single consudmer) queue for the AOF writer. While a thread holds the shard lock, it adds a job to the SPSC queue, as this ensures consistant ordering. 

### 6. AOF writer (Append Only File writer
- Records write operations for logging/recovery purposes. 
- One AOF writer consumes from all 32 shards SPSC shards.

## Planned API: 

### PING -> +PONG
- Used to establish/confirm connection with the server. 

### SET key value -> +OK, or -ERR if value doesn't match type (SET a abc int)
- If 'key' exists, it overwrites its value to 'value'
- If 'key' does not exist, it creates it with the value 'value'
- Type is not looked at when overwritng, a key with a value of string can be replaced with a int.
- If value starts with : it treated as a int, if it starts with $ it is treated as a string. 


### GET key -> :1 for an int, $hello for a string, _ if missing


### DEL key -> :1 if it existed, else :0 


### EXISTS key -> :1 or :0


### TYPE key -> +int, +string, or _ if missing


### INCR key -> :new_value, -ERR
- Increments the value of 'key' by one if it exists and the value is numeric.
- If no key exists, creates a key with the value of 1.
- If value of key is non-numeric it returns -ERR 

### DECR key -> :new_value, -ERR
- decrements the value of 'key' by one if it exists and the value is numeric.
- If no key exists, creates a key with the value of -1.
- If value of key is non-numeric it returns -ERR 


## example use
```c++
ping() // PONG
set(":1", "$abc") // +OK
set(":1", ":1") //+OK
set("$a", "$2")//+OK
set("$\"multiple words\"", ":3")//+OK

get(":1") // :1
get("$a") // $2
get("$abc") // _

del("$ABC")//:0
del("$a") // :1


exists("$a") // :0
exists(":1") // :1

type(":10") // +INT
type("$a") // _
type("$multiple words") // :3 (See 3. lexer/parser if you are confused why this works)/ 

incr(":1") // -ERR
set(":2", ":2")
incr(":2") // :3
incr(":4") // :1

decr("$5") // :-1
decr(":2") // :2 

set("$3") // -ERR
set("$4", ":abc") // -ERR

```


## streach goals
- Continous/circular hashing to dynamically adjust the number of shards.
- Develop and use my own lock free job queue for threadpool. 
- Integrate my own hashmap (github.com/QuinnHindmarsh/custom_data_structures/tree/main/hashmap/open_map)
- Support for more types.
