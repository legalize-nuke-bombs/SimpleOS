#include "disk_path.h"
#include <shared/limits.h>


static bool disk_path_is_digit(const char c) {
    return c >= '0' && c <= '9';
}


bool disk_path_parse(const char *text, disk_path *path) {
    if (text == NULL || path == NULL) {
        return false;
    }


    // TODO это как будто бред ебаный блядь есть парсер нормальный в shared
    disk_path parsed;
    const char *separator;
    if (text[0] >= 'A' && text[0] <= 'Z' && text[1] == ':') {
        parsed.disk = (uint64_t)(text[0] - 'A');
        separator = text + 1;
    }
    else {
        if (!disk_path_is_digit(text[0]) || text[0] == '0') {
            return false;
        }

        parsed.disk = 0;
        const char *cursor = text;
        while (disk_path_is_digit(*cursor)) {
            const uint64_t digit = (uint64_t)(*cursor - '0');
            if (parsed.disk > (UINT64_MAX - digit) / 10) {
                return false;
            }
            parsed.disk = parsed.disk * 10 + digit;
            cursor++;
        }
        if (*cursor != ':' || parsed.disk < 26) {
            return false;
        }
        separator = cursor;
    }

    if (separator[1] != '/') {
        return false;
    }
    parsed.path = separator + 2;
    *path = parsed;
    return true;
}
