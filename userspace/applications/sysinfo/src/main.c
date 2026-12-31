//
// Created by nikita on 27.12.2026.
//

#include <stdio.h>
#include <simple_runtime.h>
#include <kernel/interrupt/interruptions.h>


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

    uint64_t tasks_active_count;
    uint64_t tasks_lifetime_count;
    state.api->tasks_count(&tasks_active_count, &tasks_lifetime_count);
    uint64_t files_opened_count;
    uint64_t files_lifetime_count;
    state.api->files_count(&files_opened_count, &files_lifetime_count);

    clock_time time;
    if (!state.api->clock_get_time(&time)) {
        return 1;
    }

    printf("%s %s\n", os_name, os_version);
    printf("%04u-%02u-%02u %02u:%02u:%02u.%09u\n",
           time.year, time.month, time.day,
           time.hour, time.minute, time.second, time.nanosecond);
    printf("Memory %.1fMiB / %.1fMiB (total %.1fMiB)\n", memory_used_mb, memory_available_mb, memory_total_all_mb);
    printf("Active tasks: %llu. Lifetime count: %llu\n", (unsigned long long)tasks_active_count, (unsigned long long)tasks_lifetime_count);
    printf("Opened files: %llu. Lifetime count: %llu\n", (unsigned long long)files_opened_count, (unsigned long long)files_lifetime_count);

    printf("Interrupts (nonzero)\n");
    uint64_t interruptions_calls_count[INTERRUPTION_CODES_NUM];
    if (!state.api->interruptions_count(interruptions_calls_count, INTERRUPTION_CODES_NUM)) {
        return 1;
    }
    for (uint64_t i = 0; i < INTERRUPTION_CODES_NUM; i++) {
        if (interruptions_calls_count[i]) {
            printf("Interrupt %llu: %llu\n", (unsigned long long)i, (unsigned long long)interruptions_calls_count[i]);
        }
    }
    return 0;
}
