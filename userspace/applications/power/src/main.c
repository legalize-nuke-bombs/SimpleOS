#include <simple_runtime.h>
#include <kernel/power/reset.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static bool parse_delay(const char *text, uint64_t *output);


int main(const int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <reset_type> <delay>\n", argv[0]);
        return 1;
    }

    const char *reset_type = argv[1];
    uint32_t reset_type_code;
    if (strcmp(reset_type, "cold") == 0) {
        reset_type_code = SIMPLEOS_RESET_COLD;
    }
    else if (strcmp(reset_type, "warm") == 0) {
        reset_type_code = SIMPLEOS_RESET_WARM;
    }
    else if (strcmp(reset_type, "shutdown") == 0) {
        reset_type_code = SIMPLEOS_RESET_SHUTDOWN;
    }
    else {
        fprintf(stderr, "Unknown reset type: %s. Supported: cold, warm, shutdown\n", reset_type);
        return 1;
    }

    uint64_t delay_s;
    if (!parse_delay(argv[2], &delay_s)) {
        fprintf(stderr, "Invalid delay: %s\n", argv[2]);
        return 1;
    }

    const char *action = reset_type_code == SIMPLEOS_RESET_SHUTDOWN ? "Shutting down" : "Resetting";
    printf("%s in %llu seconds\n", action, (unsigned long long)delay_s);
    if (!state.api->sleep_ns(delay_s * 1000000000ULL)) {
        fprintf(stderr, "Failed to sleep\n");
        return 1;
    }

    if (!state.api->reset(reset_type_code)) {
        fprintf(stderr, "Failed to reset\n");
        return 2;
    }
    return 0;
}


static bool parse_delay(const char *text, uint64_t *output) {
    if (text == nullptr || *text == '\0') {
        return false;
    }
    for (const char *cursor = text; *cursor; cursor++) {
        if (*cursor < '0' || *cursor > '9') {
            return false;
        }
    }

    errno = 0;
    char *end = nullptr;
    const uint64_t seconds = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || seconds > UINT64_MAX / 1000000000ULL) {
        return false;
    }
    *output = seconds;
    return true;
}
