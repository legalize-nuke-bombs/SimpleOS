#pragma once

#include <shared/types.h>
#include <kernel/task/task_execute_result.h>


typedef struct task_args {
    uint64_t count;
    char **values;
} task_args;


bool task_args_create(task_args *this, const char *name, uint64_t user_args_num, const char **user_args, task_execute_error *error);
void task_args_destroy(task_args *this);
