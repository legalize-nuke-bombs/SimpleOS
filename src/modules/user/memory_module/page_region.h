//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_PAGE_REGION_H
#define SIMPLEOS_PAGE_REGION_H

#include "../../../lib/types.h"

struct buddy;

typedef struct {
    struct buddy *buddy;
    void *buffer;
    uint64_t pages_num;
    uint64_t size;
} page_region;

bool page_region_try_create(page_region *this, void *buffer, uint64_t pages_num);

void* page_region_reserve_pages(const page_region *this, uint64_t pages_num);
const void* page_region_empty_pages(const page_region *this, uint64_t pages_num);
bool page_region_free_pages(const page_region *this, void *buffer, uint64_t pages_num);
uint64_t page_region_allocated_size(const page_region *this, void *buffer);

uint64_t page_region_begin(const page_region *this);
uint64_t page_region_size(const page_region *this);

#endif //SIMPLEOS_PAGE_REGION_H
