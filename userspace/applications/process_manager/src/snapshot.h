#pragma once

#include <kernel/task/task_representation.h>


typedef struct process_snapshot {
    task_representation *tasks;
    uint64_t copied_tasks;
} process_snapshot;


bool snapshot_acquire(process_snapshot *snapshot);
void snapshot_destroy(process_snapshot *snapshot);
