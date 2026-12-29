#include <kernel/file_seek.h>
#include <shared/limits.h>


int64_t file_seek_apply(uint64_t *cursor, const uint64_t file_size, const int64_t offset, const file_seek_origin origin) {
    if (cursor == NULL) {
        return -1;
    }

    uint64_t base;
    switch (origin) {
        case file_seek_set:
            base = 0;
            break;
        case file_seek_current:
            base = *cursor;
            break;
        case file_seek_end:
            base = file_size;
            break;
        default:
            return -1;
    }

    if (base > INT64_MAX) {
        return -1;
    }
    const uint64_t position = base + (uint64_t)offset;
    if (position > INT64_MAX) {
        return -1;
    }

    *cursor = position;
    return (int64_t)position;
}
