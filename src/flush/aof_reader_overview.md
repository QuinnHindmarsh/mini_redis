# AOF reader

## Overview
- Reads the log file and converts the congtents of it to a vector of commands. 
- If it was to restore the contents itself (i.e. run the commands) this would make this unnesicarially cupled with store/execute. 
- The user of this reader is responsible for ensuring the commands are executed. 
- As only valid commands are logged each command outputed from here is valid without needing to use the parser/lexer. 
- As each write commmmand can be represented by a set, we can convert all commands to set. 

SOON: 
- NOTE: _ is the expection to set. It is actually returned as "del :key", as set can not take in ":key _". updat the other docs

## Strech goals
- As this log file only grows it doesnt scale amazingly (O(n) still)
- Its possible operations could be "flattened" reducing the amount of commands needed to be ran. 
    - e.g. with 
        - set :1 :0
        - set :1 :1
        - incr :1
        - decr :1
    - this is reprresented as 4 set operations, however the first 3 are redundent. This could be simply represented as "set :1 :1"
- If we flatten this we can then update what is atually recorded inside the log file. 
- This responsability may actually sit inside the writer. 
- Another way of looking at it is we can periodicially take snapshots representing the whole state of store at certain points, however this is essentially equivilent. 

