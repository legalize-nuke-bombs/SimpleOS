#pragma once

#include <shared/types.h>

typedef enum {
    file_seek_set,
    file_seek_current,
    file_seek_end
} file_seek_origin;

int64_t file_seek_apply(uint64_t *cursor, uint64_t file_size, int64_t offset, file_seek_origin origin);
