#pragma once

#include <shared/tlist.h>
#include "file_offer.h"
#include "modules/user/heap_module/heap_module.h"


TLIST_DEFINE(file_offer_list, file_offer, heap_module_allocate, heap_module_free);

typedef struct file_offers {
    file_offer_list list;
    uint64_t next_id;
} file_offers;


void file_offers_create(file_offers *this);
void file_offers_destroy(file_offers *this);
bool file_offers_add(file_offers *this, file_offer *offer);
const file_offer* file_offers_find(const file_offers *this, uint64_t id);
bool file_offers_remove(file_offers *this, uint64_t id);
