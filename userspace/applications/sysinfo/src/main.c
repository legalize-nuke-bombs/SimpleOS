//
// Created by nikita on 27.12.2026.
//

#include <stdio.h>
#include <simple_runtime.h>


int main() {
    const char *os_name;
    const char *os_version;
    state.api->os_name(&os_name, &os_version);

    uint64_t memory_used_raw;
    uint64_t memory_total_raw;
    state.api->memory_get_stats(&memory_used_raw, &memory_total_raw);
    const float memory_used_mb = (float)memory_used_raw / 1024.f / 1024.f;
    const float memory_total_mb = (float)memory_total_raw / 1024.f / 1024.f;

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
    printf("Memory %.1fMB / %.1fMB\n", memory_used_mb, memory_total_mb);
    printf("Active tasks: %llu. Tombstones: %llu. Lifetime count: %llu\n", (unsigned long long)tasks_active_count, (unsigned long long)tasks_tombstones_count, (unsigned long long)tasks_lifetime_count);
    printf("Opened files: %llu. Lifetime count: %llu\n", (unsigned long long)files_open_count, (unsigned long long)files_lifetime_count);

    return 0;
}