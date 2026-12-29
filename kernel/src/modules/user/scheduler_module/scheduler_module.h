//
// Created by nikita on 18.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include "task.h"
#include <kernel/events/event_unreliable.h>
#include <kernel/events/event_reliable.h>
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
TDICT_DEFINE(tasks_tombstones, uint64_t, struct task_tombstone, tasks_hash_fn, tasks_equals_fn, heap_module_allocate, heap_module_free);

struct task *scheduler_module_current_task();
struct task *scheduler_module_get_task(uint64_t pid);
bool scheduler_module_push_unreliable_event(uint64_t pid, const event_unreliable *e);
bool scheduler_module_push_reliable_event(uint64_t pid, const event_reliable *e);
bool scheduler_module_file_share(uint64_t target_pid, uint64_t count, const uint64_t *fds);
bool scheduler_module_file_share_accept(uint64_t source_pid, uint64_t offer_id, uint64_t count, uint64_t *fds);
bool scheduler_module_file_share_reject(uint64_t source_pid, uint64_t offer_id);
bool scheduler_module_get_task_representation(uint64_t pid, task_representation *representation);
struct task_shared_resources *scheduler_module_get_shared_resources();
tasks *scheduler_module_get_tasks();
tasks_tombstones *scheduler_module_get_tasks_tombstones();
uint64_t scheduler_module_get_tasks_lifetime_count();

api *scheduler_module_get_api();
void scheduler_module_api_reset(api *table);

task_execute_result scheduler_module_register_task(const char *name, const void *data, uint64_t size, file_handle stdout, file_handle stderr, bool block_untrusted, uint64_t user_args_num, const char **user_args);
