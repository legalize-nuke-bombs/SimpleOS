#pragma once

#include <shared/types.h>
#include <kernel/task_representation.h>

#define TASK_TOMBSTONES_CAPACITY 4096

typedef struct task_tombstone {
    uint64_t pid;
    int64_t exit_code;
} task_tombstone;

typedef struct tasks_tombstones {
    task_tombstone entries[TASK_TOMBSTONES_CAPACITY];
    uint64_t begin;
    uint64_t count;
} tasks_tombstones;

typedef struct tasks_tombstones_iterator {
    uint64_t offset;
} tasks_tombstones_iterator;

void tasks_tombstones_create(tasks_tombstones *this);
void tasks_tombstones_destroy(tasks_tombstones *this);
void tasks_tombstones_add(tasks_tombstones *this, const task_tombstone *tombstone);
const task_tombstone* tasks_tombstones_get(const tasks_tombstones *this, uint64_t pid);
uint64_t tasks_tombstones_count(const tasks_tombstones *this);
tasks_tombstones_iterator tasks_tombstones_begin(const tasks_tombstones *this);
bool tasks_tombstones_next(const tasks_tombstones *this, tasks_tombstones_iterator *iterator, const task_tombstone **tombstone);

task_representation task_tombstone_get_representation(const struct task_tombstone *this);
