//
// Created by nikita on 19.12.2026.
//

#pragma once


#include "api.h"


#define TASK_START_ARGS_MAGIC 0x53494D504C454F54ULL
#define TASK_START_ARGS_VERSION 15


struct task_start_args {
    uint64_t magic;
    uint64_t version;
    const api *api;
    uint64_t args_num; const char **args;
};
