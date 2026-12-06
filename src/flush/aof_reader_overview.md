# AOF reader

## Overview
- Reads the log file and converts its contents to a vector of commands.
- If it was to restore the contents itself (i.e. run the commands) this would make it unnecessarily coupled with store/execute.
- The user of this reader is responsible for ensuring the commands are executed.
- Each line is "<key> <value_or_null>" (see aof_writer_overview.md). Every write command is logged this way, so there are only two cases:
    - `<key> <value>` -> SET key value (set, incr and decr are all logged as the value afterwards)
    - `<key> _` -> DEL key (a command's args can't hold null, so this can't be a SET)
- Only valid commands are logged, so the lexer and parser aren't used. Each side is converted with Value_util::of_string, the inverse of to_request_string. The reader checks for `_` before calling it, so of_string only has to return a Value.
- Any line the writer couldn't have produced throws AOF001 with the file and line number, rather than being skipped. This includes a final line cut off by a crash.

## Stretch goals
- As this log file only grows it doesn't scale amazingly (O(n) still)
- It's possible operations could be "flattened" reducing the amount of commands needed to be run. 
    - e.g. with 
        - set :1 :0
        - set :1 :1
        - incr :1
        - decr :1
    - this is represented as 4 set operations, however the first 3 are redundant. This could be simply represented as "set :1 :1"
- If we flatten this we can then update what is actually recorded inside the log file. 
- This responsibility may actually sit inside the writer. 
- Another way of looking at it is we can periodically take snapshots representing the whole state of store at certain points, however this is essentially equivalent. 

