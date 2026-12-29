#pragma once

#include <shared/types.h>
#include "task_state.h"

typedef struct {
    uint64_t pid;
    const char *name;
    const char *trusted_name;
    enum task_state state;
    int64_t exit_code;
} task_representation;
