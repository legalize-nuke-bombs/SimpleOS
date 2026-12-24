//
// Created by nikita on 18.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include "task.h"

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

execute_status scheduler_module_register_task(const char *name, const void *data, uint64_t size, uint64_t parent, bool block_untrusted, uint64_t args_num, const char **args);
