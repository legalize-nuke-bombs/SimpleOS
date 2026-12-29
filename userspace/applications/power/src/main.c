#include <simple_runtime.h>
#include <loader/boot_runtime.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int main(const int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <reset_type> <delay>\n", argv[0]);
        return 1;
    }

    const char *reset_type = argv[1];
    uint32_t reset_type_code;
    if (strcmp(reset_type, "cold") == 0) {
        reset_type_code = BOOT_RESET_COLD;
    }
    else if (strcmp(reset_type, "warm") == 0) {
        reset_type_code = BOOT_RESET_WARM;
    }
    else if (strcmp(reset_type, "shutdown") == 0) {
        reset_type_code = BOOT_RESET_SHUTDOWN;
    }
    else {
        fprintf(stderr, "Unknown reset type: %s. Supported: cold, warm, shutdown\n", reset_type);
        return 1;
    }

    char *endptr;
    const uint64_t delay_s = strtoull(argv[2], &endptr, 0);
    if (argv[2][0] == '\0' || argv[2][0] == '-' || *endptr != '\0') {
        fprintf(stderr, "Invalid delay: %s\n", argv[2]);
        return 1;
    }

    const char *action = reset_type_code == BOOT_RESET_SHUTDOWN ? "Shutting down" : "Resetting";
    printf("%s in %llu seconds\n", action, (unsigned long long)delay_s);

    const uint64_t ns_per_s = 1000000000ULL;
    const uint64_t delay_ns = (delay_s > UINT64_MAX / ns_per_s) ? UINT64_MAX : (delay_s * ns_per_s);

    uint64_t start;
    state.api->clock_get_ns(&start);
    while (true) {
        uint64_t current;
        state.api->clock_get_ns(&current);
        if (current - start >= delay_ns) {
            break;
        }
    }

    if (!state.api->reset(reset_type_code)) {
        fprintf(stderr, "Failed to reset\n");
        return 2;
    }
    return 0;
}
