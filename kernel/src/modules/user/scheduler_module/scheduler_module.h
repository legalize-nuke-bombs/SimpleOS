//
// Created by nikita on 18.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include "task.h"
#include <kernel/task/child_exit.h>
#include <kernel/input/input_event.h>
#include <shared/tdict.h>
#include <shared/hash.h>

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

static uint64_t tasks_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool tasks_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(tasks, uint64_t, struct task, tasks_hash_fn, tasks_equals_fn, heap_module_allocate, heap_module_free);

uint64_t scheduler_module_current_pid();
struct task *scheduler_module_get_task(uint64_t pid);
bool scheduler_module_push_input(uint64_t pid, const input_event *event);
child_exit_result scheduler_module_take_any_child_exit(child_exit *exit);
child_exit_result scheduler_module_take_specific_child_exit(uint64_t pid, child_exit *exit);
void scheduler_module_tasks_count(uint64_t *active_count, uint64_t *lifetime_count);
uint64_t scheduler_module_tasks_list(task_representation *representations, uint64_t len);

void scheduler_module_set_api(const api *api);

task_execute_result scheduler_module_register_task(uint64_t parent_pid, const char *name, const void *data, uint64_t size, bool block_untrusted, const uint64_t *stdio, uint64_t user_args_num, const char **user_args);
