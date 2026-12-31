#include "ini.h"
#include "ini/inih/ini.h"


int32_t ini_parse_buffer(const char *buffer, const uint64_t size, ini_handler_t handler, void *user) {
    if (handler == nullptr || (buffer == nullptr && size > 0)) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }

    int32_t line_num = 1;
    for (uint64_t i = 0; i < size; i++) {
        if (buffer[i] == '\0') {
            return line_num;
        }
        if (buffer[i] == '\n') {
            line_num++;
        }
    }
    return ini_parse_string_length(buffer, size, handler, user);
}
