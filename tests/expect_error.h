#pragma once
#include "../src/types/error.h" // Error, Error_util::id

#include <gtest/gtest.h> // ADD_FAILURE, EXPECT_EQ

// Like EXPECT_THROW(statement, Error), but also checks the error's code,
// so a test can't pass because the wrong error was thrown.
// Comparing ids (not the enum) means a failure prints e.g. "LEXER001" vs "LEXER003".
#define EXPECT_ERROR(statement, expected_code)                                              \
    do                                                                                      \
    {                                                                                       \
        try                                                                                 \
        {                                                                                   \
            static_cast<void>(statement);                                                   \
            ADD_FAILURE() << "no error thrown, expected " << Error_util::id(expected_code); \
        }                                                                                   \
        catch (const Error &e)                                                              \
        {                                                                                   \
            EXPECT_EQ(Error_util::id(e.code()), Error_util::id(expected_code)) << e.what(); \
        }                                                                                   \
    } while (false)
