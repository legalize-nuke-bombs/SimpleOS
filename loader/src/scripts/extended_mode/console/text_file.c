//
// Created by nikita on 21.12.2026.
//

#include "text_file.h"


bool text_file_is_plain(const void *data, const uint64_t size) {
    if ((data == nullptr && size > 0) || size >= TEXT_FILE_CAPACITY) {
        return false;
    }

    const uint8_t *bytes = data;
    for (uint64_t i = 0; i < size; i++) {
        if (bytes[i] == 0) {
            return false;
        }
    }
    return true;
}
