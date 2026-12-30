#pragma once

#include <shared/types.h>

typedef enum child_exit_result {
    child_exit_taken,
    child_exit_not_ready,
    child_exit_no_child
} child_exit_result;

typedef struct child_exit {
    uint64_t pid;
    int64_t exit_code;
} child_exit;
