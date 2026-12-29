//
// Created by nikita on 18.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include "task.h"
#include <kernel/child_exit.h>
#include <kernel/input/input_event.h>
#include <kernel/file_offer_inbox.h>
#include <shared/tdict.h>
#include <shared/hash.h>

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

struct task_shared_resources;

static uint64_t tasks_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool tasks_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(tasks, uint64_t, struct task, tasks_hash_fn, tasks_equals_fn, heap_module_allocate, heap_module_free);

struct task *scheduler_module_current_task();
struct task *scheduler_module_get_task(uint64_t pid);
bool scheduler_module_push_input(uint64_t pid, const input_event *e);
bool scheduler_module_push_file_offer(uint64_t pid, const file_offer_inbox_entry *entry);
bool scheduler_module_file_share(uint64_t target_pid, uint64_t count, const uint64_t *fds);
bool scheduler_module_file_share_accept(uint64_t source_pid, uint64_t offer_id, uint64_t count, uint64_t *fds);
bool scheduler_module_file_share_reject(uint64_t source_pid, uint64_t offer_id);
child_exit_result scheduler_module_take_any_child_exit(child_exit *exit);
child_exit_result scheduler_module_take_specific_child_exit(uint64_t pid, child_exit *exit);
bool scheduler_module_task_is_alive(uint64_t pid);
struct task_shared_resources *scheduler_module_get_shared_resources();

api *scheduler_module_get_api();
void scheduler_module_api_reset(api *table);

task_execute_result scheduler_module_register_task(uint64_t parent_pid, const char *name, const void *data, uint64_t size, file_handle stdout, file_handle stderr, bool block_untrusted, uint64_t user_args_num, const char **user_args);
