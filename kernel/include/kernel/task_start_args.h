//
// Created by nikita on 19.12.2026.
//

#pragma once


#include "api.h"


#define TASK_START_ARGS_MAGIC 0x53494D504C454F54ULL
#define TASK_START_ARGS_VERSION 20
#define TASK_ARGS_MAX_TOTAL_SIZE (2ULL * 1024 * 1024)
#define TASK_ARG_MAX_SIZE (128ULL * 1024)


struct task_start_args {
    uint64_t magic;
    uint64_t version;
    const api *api;
    uint64_t args_num;
    char **args;
    uint64_t pid;
    uint64_t stdout_pid;
    uint64_t stderr_pid;
};

_Static_assert(sizeof(struct task_start_args) == 64, "Invalid task start arguments size");
