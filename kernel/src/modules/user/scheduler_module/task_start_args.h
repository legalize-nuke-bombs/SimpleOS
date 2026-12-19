//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_START_ARGS_H
#define SIMPLEOS_TASK_START_ARGS_H

#include "modules/core/api_module/api.h"

struct task_start_args {
    uint64_t pid;
    api *api;
};

#endif //SIMPLEOS_TASK_START_ARGS_H
