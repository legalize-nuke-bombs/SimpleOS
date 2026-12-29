#pragma once

#include <shared/types.h>
#include <kernel/events/event_reliable_files_shared.h>
#include "modules/user/disk_module/file.h"


typedef struct file_offer {
    uint64_t id;
    uint64_t target_pid;
    uint64_t count;
    file_handle files[FILE_SHARE_MAX_FILES];
} file_offer;


void file_offer_create(file_offer *this);
void file_offer_destroy(file_offer *this);
