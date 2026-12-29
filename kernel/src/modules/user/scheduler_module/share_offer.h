#pragma once

#include <shared/tlist.h>
#include "events/event_reliable_files_shared.h"
#include "modules/user/disk_module/file.h"
#include "modules/user/heap_module/heap_module.h"


typedef struct share_offer {
    uint64_t id;
    uint64_t target_pid;
    uint64_t count;
    file_handle handles[FILE_SHARE_MAX_FILES];
} share_offer;

TLIST_DEFINE(share_offers, share_offer, MALLOC, FREE);

void share_offer_create(share_offer *this);
void share_offer_destroy(share_offer *this);

void share_offers_destroy_all(share_offers *this);
share_offer* share_offers_find(share_offers *this, uint64_t id);
bool share_offers_remove(share_offers *this, uint64_t id);
