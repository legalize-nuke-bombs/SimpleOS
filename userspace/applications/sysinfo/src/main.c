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

    clock_time time;
    if (!state.api->clock_get_time(&time)) {
        return 1;
    }

    uint64_t files_open_count;
    uint64_t files_lifetime_count;
    state.api->files_count(&files_open_count, &files_lifetime_count);

    printf("%s %s\n", os_name, os_version);
    printf("%04u-%02u-%02u %02u:%02u:%02u.%09u\n",
           time.year, time.month, time.day,
           time.hour, time.minute, time.second, time.nanosecond);
    printf("Memory %.1fMiB / %.1fMiB (total %.1fMiB)\n", memory_used_mb, memory_available_mb, memory_total_all_mb);
    printf("Opened files: %llu. Lifetime count: %llu\n", (unsigned long long)files_open_count, (unsigned long long)files_lifetime_count);

    printf("Interruptions calls count\n");
    uint64_t interruptions_calls_count[INTERRUPTION_CODES_NUM];
    if (!state.api->interruptions_count(interruptions_calls_count, INTERRUPTION_CODES_NUM)) {
        return 1;
    }
    for (uint64_t i = 0; i + 8 <= sizeof(interruptions_calls_count) / sizeof(interruptions_calls_count[0]); i += 8) {
        for (uint64_t j = 0; j < 8; j++) {
            printf("%llu ", (unsigned long long)interruptions_calls_count[i + j]);
        }
        printf("\n");
    }
    return 0;
}
