#pragma once

#include <shared/types.h>


#define FILE_SHARE_MAX_FILES 8

typedef struct {
    uint64_t source_pid;
    uint64_t count;
    uint64_t fds[FILE_SHARE_MAX_FILES];
} event_files_shared;
