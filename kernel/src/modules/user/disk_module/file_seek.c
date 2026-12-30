#include <kernel/fs/file_seek.h>
#include <shared/limits.h>
#include <kernel/fs/file_error.h>


int64_t file_seek_apply(uint64_t *cursor, const uint64_t file_size, const int64_t offset, const file_seek_origin origin) {
    if (cursor == NULL) {
        return file_error_invalid_argument;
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
            return file_error_invalid_argument;
    }

    if (base > INT64_MAX) {
        return file_error_invalid_argument;
    }
    const uint64_t position = base + (uint64_t)offset;
    if (position > INT64_MAX) {
        return file_error_invalid_argument;
    }

    *cursor = position;
    return (int64_t)position;
}
