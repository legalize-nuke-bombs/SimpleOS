//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_SCHEDULER_MODULE_H
#define SIMPLEOS_SCHEDULER_MODULE_H

#include "modules/user_module.h"
#include "task.h"

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

void scheduler_module_register_task(const char *name, const void *data, uint64_t size, uint64_t parent, bool block_untrusted, uint64_t args_num, const char **args);

#endif //SIMPLEOS_SCHEDULER_MODULE_H
