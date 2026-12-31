#include "disk_path.h"
#include <shared/string.h>


bool disk_path_parse(const char *text, disk_path *path) {
    if (text == nullptr || path == nullptr) {
        return false;
    }

    const char *cursor = text;
    uint64_t device_size;
    const char *device = string_next_word(&cursor, ":", &device_size);
    if (device == nullptr || device != text || device[device_size] != ':' || cursor[0] != '/') {
        return false;
    }

    disk_path parsed = {.path = cursor + 1};
    if (device_size == 1 && device[0] >= 'A' && device[0] <= 'Z') {
        parsed.disk = (uint64_t)(device[0] - 'A');
    }
    else {
        if (device[0] < '1' || device[0] > '9') {
            return false;
        }
        if (!string_parse_u64(device, device + device_size, 10, &parsed.disk) || parsed.disk < 26) {
            return false;
        }
    }

    *path = parsed;
    return true;
}
