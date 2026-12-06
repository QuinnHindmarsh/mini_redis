# Dev notes
- Designed to be an overview of how to work in this codebase.
- Contains the processes for adding functionality.


## Adding a new keyword
1. Add keyword to src/types/keyword.h enum
2. Update the arg_count and names arrays. Its index in the enum must match the index in the array. Keep these values static. Names must be uppercase and not start with $ or :. 
3. Add the keyword to the switch in src/store/execute.cpp
4. Add the interface that will implement this keyword to store.
5. Add new errors to src/types/error.h and docs/errors.md if needed.
6. Add test cases to tests/lexer_test.cpp (keyword is recognised), tests/parser_test.cpp (right and wrong arg counts), tests/execute_test.cpp and tests/pipeline_test.cpp (the reply format end to end), and tests/store_test.cpp.
7. Add the new command to readme.md.
Note: if the keyword requires more advanced functionality, such as requiring specific args to be a certain type, the parser will need restructuring.
