#pragma once

#include <shared/types.h>


#define FILE_SHARE_MAX_FILES 8


typedef enum file_share_result {
    file_share_received,
    file_share_empty,
    file_share_invalid_argument
} file_share_result;

typedef struct file_offer_inbox_entry {
    uint64_t source_pid;
    uint64_t offer_id;
    uint64_t count;
    uint64_t source_fds[FILE_SHARE_MAX_FILES];
} file_offer_inbox_entry;
