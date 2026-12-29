//
// Created by nikita on 27.12.2026.
//

#include <stdio.h>
#include <simple_runtime.h>
#include <stdlib.h>


static const char* task_state_name(const enum task_state task_state) {
    switch (task_state) {
        case task_state_created:
            return "created";
        case task_state_running:
            return "running";
        case task_state_interrupted:
            return "interrupted";
        case task_state_finished_zombie:
            return "finished_zombie";
        case task_state_finished_destroyed:
            return "finished_destroyed";
        default:
            return "unknown";
    }
}


int main() {
    const char *os_name;
    const char *os_version;
    state.api->os_name(&os_name, &os_version);

    uint64_t memory_used_raw;
    uint64_t memory_available_raw;
    uint64_t memory_total_all_raw;
    state.api->memory_get_stats(&memory_used_raw, &memory_available_raw, &memory_total_all_raw);
    const float memory_used_mb = (float)memory_used_raw / 1024.f / 1024.f;
    const float memory_available_mb = (float)memory_available_raw / 1024.f / 1024.f;
    const float memory_total_all_mb = (float)memory_total_all_raw / 1024.f / 1024.f;

    clock_time time;
    state.api->clock_get_time(&time);

    uint64_t tasks_active_count;
    uint64_t tasks_tombstones_count;
    uint64_t tasks_lifetime_count;
    state.api->tasks_count(&tasks_active_count, &tasks_tombstones_count, &tasks_lifetime_count);

    uint64_t files_open_count;
    uint64_t files_lifetime_count;
    state.api->files_count(&files_open_count, &files_lifetime_count);

    printf("%s %s\n", os_name, os_version);
    printf("%04u-%02u-%02u %02u:%02u:%02u.%09u\n",
           time.year, time.month, time.day,
           time.hour, time.minute, time.second, time.nanosecond);
    printf("Memory %.1fMB / %.1fMB (total %.1fMB)\n", memory_used_mb, memory_available_mb, memory_total_all_mb);
    printf("Active tasks: %llu. Tombstones: %llu. Lifetime count: %llu\n", (unsigned long long)tasks_active_count, (unsigned long long)tasks_tombstones_count, (unsigned long long)tasks_lifetime_count);
    printf("Opened files: %llu. Lifetime count: %llu\n", (unsigned long long)files_open_count, (unsigned long long)files_lifetime_count);

    uint64_t tasks_count = tasks_active_count + tasks_tombstones_count;
    task_representation *tasks = calloc(tasks_count, sizeof(task_representation));
    if (tasks == NULL) {
        goto done;
    }
    tasks_count = state.api->tasks_list(tasks, tasks_count, true);
    for (uint64_t i = 0; i < tasks_count; i++) {
        const task_representation task = tasks[i];
        printf("Task %llu %s (%s) - %s", (unsigned long long)task.pid, task.name[0] ? task.name : "(unknown)", task.trusted_name ? task.trusted_name : "untrusted", task_state_name(task.state));
        if (task.state == task_state_finished_zombie) {
            printf(" (exit code %lld)", (long long)task.exit_code);
        }
        else if (task.state == task_state_finished_destroyed) {
            printf(" (exit code unavailable)");
        }
        printf("\n");
    }

    printf("Interruptions calls count\n");
    uint64_t interruptions_calls_count[256];
    state.api->interruptions_count(interruptions_calls_count);
    for (uint64_t i = 0; i + 8 <= sizeof(interruptions_calls_count) / sizeof(interruptions_calls_count[0]); i += 8) {
        for (uint64_t j = 0; j < 8; j++) {
            printf("%llu ", (unsigned long long)interruptions_calls_count[i + j]);
        }
        printf("\n");
    }

done:
    if (tasks != NULL) {
        free(tasks);
    }
    return 0;
}
