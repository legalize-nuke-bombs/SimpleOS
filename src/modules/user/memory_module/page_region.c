//
// Created by nikita on 12.12.2026.
//

#include "page_region.h"
#include "../../../lib/buddy_alloc/buddy.h"
#include "../../../lib/limits.h"
#include "mpage.h"


static bool page_region_request_size(const uint64_t pages_num, uint64_t *size) {
    if (pages_num == 0 || pages_num > UINT64_MAX / MPAGE_SIZE) {
        return false;
    }
    *size = pages_num * MPAGE_SIZE;
    return true;
}


bool page_region_try_create(page_region *this, void *buffer, const uint64_t pages_num) {
    uint64_t size;
    if (buffer == NULL || (uint64_t)buffer % MPAGE_SIZE != 0 ||
        !page_region_request_size(pages_num, &size)) {
        return false;
    }

    struct buddy *buddy = buddy_embed_alignment(buffer, size, MPAGE_SIZE);
    if (buddy == NULL) {
        return false;
    }

    *this = (page_region){
        .buddy = buddy,
        .buffer = buffer,
        .pages_num = pages_num,
        .size = size,
    };
    return true;
}

void* page_region_reserve_pages(const page_region *this, const uint64_t pages_num) {
    uint64_t size;
    if (!page_region_request_size(pages_num, &size)) {
        return NULL;
    }
    return buddy_malloc(this->buddy, size);
}

const void* page_region_empty_pages(const page_region *this, const uint64_t pages_num) {
    void *buffer = page_region_reserve_pages(this, pages_num);
    if (buffer != NULL) {
        buddy_free(this->buddy, buffer);
    }
    return buffer;
}

bool page_region_free_pages(const page_region *this, void *buffer, const uint64_t pages_num) {
    uint64_t size;
    if (!page_region_request_size(pages_num, &size)) {
        return false;
    }
    return buddy_safe_free(this->buddy, buffer, size) == BUDDY_SAFE_FREE_SUCCESS;
}

uint64_t page_region_allocated_size(const page_region *this, void *buffer) {
    return buddy_alloc_size(this->buddy, buffer);
}


uint64_t page_region_begin(const page_region *this) {
    return (uint64_t)this->buffer;
}
uint64_t page_region_size(const page_region *this) {
    return this->size;
}
