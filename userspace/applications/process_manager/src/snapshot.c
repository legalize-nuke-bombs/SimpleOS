#include "snapshot.h"
#include <simple_runtime.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#define SNAPSHOT_MAX_ATTEMPTS 8


static bool snapshot_grow(process_snapshot *snapshot, uint64_t capacity);
static int snapshot_compare_tasks(const void *left, const void *right);


bool snapshot_acquire(process_snapshot *const snapshot) {
    if (snapshot == nullptr) {
        return false;
    }
    snapshot->tasks = nullptr;
    snapshot->copied_tasks = 0;

    uint64_t capacity;
    state.api->tasks_count(&capacity, nullptr);
    for (uint64_t attempt = 0; attempt < SNAPSHOT_MAX_ATTEMPTS; attempt++) {
        if (!snapshot_grow(snapshot, capacity)) {
            snapshot_destroy(snapshot);
            return false;
        }

        const uint64_t copied_tasks = state.api->tasks_list(snapshot->tasks, capacity);
        if (copied_tasks > capacity) {
            puts("process_manager: received an invalid task list");
            snapshot_destroy(snapshot);
            return false;
        }

        uint64_t current_tasks;
        state.api->tasks_count(&current_tasks, nullptr);
        if (current_tasks > capacity) {
            capacity = current_tasks;
            continue;
        }

        snapshot->copied_tasks = copied_tasks;
        if (snapshot->copied_tasks > 1) {
            qsort(snapshot->tasks, snapshot->copied_tasks, sizeof(task_representation), snapshot_compare_tasks);
        }
        return true;
    }

    puts("process_manager: task list changed too often; please try again");
    snapshot_destroy(snapshot);
    return false;
}


void snapshot_destroy(process_snapshot *const snapshot) {
    if (snapshot == nullptr) {
        return;
    }
    free(snapshot->tasks);
    snapshot->tasks = nullptr;
    snapshot->copied_tasks = 0;
}


static bool snapshot_grow(process_snapshot *const snapshot, const uint64_t capacity) {
    if (capacity == 0) {
        return true;
    }
    if (capacity > SIZE_MAX / sizeof(task_representation)) {
        puts("process_manager: task list is too large");
        return false;
    }

    task_representation *const tasks = realloc(snapshot->tasks, capacity * sizeof(task_representation));
    if (tasks == nullptr) {
        puts("process_manager: not enough memory for a task list");
        return false;
    }
    snapshot->tasks = tasks;
    return true;
}


static int snapshot_compare_tasks(const void *const left, const void *const right) {
    const task_representation *const left_task = left;
    const task_representation *const right_task = right;
    if (left_task->pid < right_task->pid) {
        return -1;
    }
    if (left_task->pid > right_task->pid) {
        return 1;
    }
    return 0;
}
