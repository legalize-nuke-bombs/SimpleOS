//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_START_ARGS_H
#define SIMPLEOS_TASK_START_ARGS_H


#include "api.h"


#define TASK_START_ARGS_MAGIC 0x53494D504C454F54ULL
#define TASK_START_ARGS_VERSION 7


struct task_start_args {
    uint64_t magic;
    uint64_t version;
    const api *api;
    uint64_t args_num; const char **args;
};

#endif //SIMPLEOS_TASK_START_ARGS_H
