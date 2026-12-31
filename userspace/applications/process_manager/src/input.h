#pragma once

#include <shared/types.h>


typedef enum input_result {
    input_result_line,
    input_result_eof,
    input_result_too_long,
    input_result_error,
} input_result;


input_result input_read_line(char *buffer, uint64_t capacity);
