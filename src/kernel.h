//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_KERNEL_H
#define SIMPLEOS_KERNEL_H

#include "modules/core/api_module/api.h"

struct task_start_args {
    const api *api;
    uint64_t pid;
};

#endif //SIMPLEOS_KERNEL_H
