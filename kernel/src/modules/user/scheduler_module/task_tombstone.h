#pragma once

#include <shared/types.h>

struct task_tombstone {
    uint64_t pid;
    char *name;
    const char *trusted_name;
    int64_t exit_code;
};

// TODO схуяли тут нет построения representation