#include "input.h"
#include <simple_runtime.h>
#include <kernel/fs/file_error.h>


input_result input_read_line(char *const buffer, const uint64_t capacity) {
    if (buffer == nullptr || capacity < 2) {
        return input_result_error;
    }

    uint64_t size = 0;
    bool too_long = false;
    while (true) {
        char c;
        const int64_t read = state.api->file_read(0, 1, &c);
        if (read == 1) {
            if (c == '\r') {
                continue;
            }
            if (c == '\n') {
                break;
            }
            if (size + 1 < capacity) {
                buffer[size++] = c;
            }
            else {
                too_long = true;
            }
            continue;
        }
        if (read == file_error_would_block) {
            sleep_ns(1000000ULL);
            continue;
        }
        if (read != 0) {
            return input_result_error;
        }
        if (size == 0 && !too_long) {
            return input_result_eof;
        }
        break;
    }

    buffer[size] = '\0';
    return too_long ? input_result_too_long : input_result_line;
}
