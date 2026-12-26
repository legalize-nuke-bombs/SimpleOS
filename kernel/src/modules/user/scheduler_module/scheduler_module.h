//
// Created by nikita on 18.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include "task.h"

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

struct task_shared_resources;

struct task *scheduler_module_current_task();
struct task *scheduler_module_get_task(uint64_t pid);
bool scheduler_module_get_task_representation(uint64_t pid, task_representation *representation);
struct task_shared_resources *scheduler_module_get_shared_resources();
api *scheduler_module_get_api();
void scheduler_module_api_reset(api *table);

task_execute_result scheduler_module_register_task(const char *name, const void *data, uint64_t size, file_handle stdout, file_handle stderr, bool block_untrusted, uint64_t args_num, const char **args);
