#pragma once

#include <shared/types.h>
#include "task_state.h"

#define TASK_NAME_SIZE 64

typedef struct task_representation {
    uint64_t pid;
    char name[TASK_NAME_SIZE];
    const char *trusted_name;
    enum task_state state;
    int64_t exit_code;
} task_representation;
