//
// Created by nikita on 19.12.2026.
//

#pragma once


#include <kernel/api.h>


#define TASK_START_ARGS_MAGIC 0x53494D504C454F54ULL
#define TASK_START_ARGS_VERSION 28
#define TASK_ARGS_MAX_TOTAL_SIZE (2ULL * 1024 * 1024)
#define TASK_ARG_MAX_SIZE (128ULL * 1024)


struct task_start_args {
    uint64_t magic;
    uint64_t version;
    const api *api;
    uint64_t args_num;
    char **args;
    uint64_t pid;
};

_Static_assert(sizeof(struct task_start_args) == 48, "Invalid task start arguments size");
