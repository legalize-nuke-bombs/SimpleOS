#pragma once

#include <shared/types.h>

typedef enum task_execute_error {
    task_execute_error_untrusted,
    task_execute_error_unsupported_image,
    task_execute_error_invalid_image,
    task_execute_error_memory_error,
    task_execute_error_invalid_stdout,
    task_execute_error_invalid_stderr,
    task_execute_error_invalid_argument,
    task_execute_error_pid_exhausted,
    task_execute_error_invalid_parent
} task_execute_error;

typedef struct task_execute_result {
    bool ok;
    union {
        uint64_t pid;
        task_execute_error error;
    };
} task_execute_result;
