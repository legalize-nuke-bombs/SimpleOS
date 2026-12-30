#pragma once

typedef enum {
    file_error_ok = 0,
    file_error_invalid_argument = -1,
    file_error_not_found = -2,
    file_error_already_exists = -3,
    file_error_read_only = -4,
    file_error_memory = -5,
    file_error_no_resources = -6,
    file_error_unsupported = -7,
    file_error_bad_descriptor = -8,
    file_error_io = -9,
    file_error_would_block = -10,
    file_error_broken_pipe = -11
} file_error;
