#pragma once

#include <shared/types.h>

#define FILE_SHARE_MAX_FILES 8

typedef struct file_offer_inbox_entry {
    uint64_t source_pid;
    uint64_t offer_id;
    uint64_t count;
    uint64_t source_fds[FILE_SHARE_MAX_FILES];
} file_offer_inbox_entry;
