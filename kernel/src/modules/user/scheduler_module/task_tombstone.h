#pragma once

#include <shared/types.h>
#include <kernel/task_representation.h>

struct task_tombstone {
    uint64_t pid;
    char *name;
    const char *trusted_name;
    int64_t exit_code;
};

task_representation task_tombstone_get_representation(const struct task_tombstone *this);
