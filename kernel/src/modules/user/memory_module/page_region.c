//
// Created by nikita on 12.12.2026.
//

#include "page_region.h"
#include "buddy_alloc/buddy.h"
#include <shared/limits.h>
#include <kernel/memory/page_size.h>


static bool page_region_request_size(const uint64_t pages_num, uint64_t *size);


bool page_region_try_create(page_region *this, void *buffer, const uint64_t pages_num) {
    uint64_t size;
    if (buffer == NULL || (uint64_t)buffer % MEMORY_PAGE_SIZE ||
        !page_region_request_size(pages_num, &size)) {
        return false;
    }

    struct buddy *buddy = buddy_embed_alignment(buffer, size, MEMORY_PAGE_SIZE);
    if (buddy == NULL) {
        return false;
    }

    *this = (page_region){
        .buddy = buddy,
        .buffer = buffer,
        .size = size,
        .free_bytes = buddy_arena_free_size(buddy),
    };
    return true;
}

void* page_region_reserve_pages(page_region *this, const uint64_t pages_num, uint64_t *allocated_size) {
    uint64_t size;
    if (allocated_size == NULL || !page_region_request_size(pages_num, &size)) {
        return NULL;
    }

    void *pointer = buddy_malloc(this->buddy, size);
    if (pointer == NULL) {
        return NULL;
    }

    *allocated_size = buddy_alloc_size(this->buddy, pointer);
    this->free_bytes -= *allocated_size;
    return pointer;
}
uint64_t page_region_free_pages(page_region *this, void *buffer) {
    const uint64_t size = buddy_alloc_size(this->buddy, buffer);
    if (size == 0 || buddy_safe_free(this->buddy, buffer, size) != BUDDY_SAFE_FREE_SUCCESS) {
        return 0;
    }

    this->free_bytes += size;
    return size;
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


uint64_t page_region_used(const page_region *this) {
    return this->size - this->free_bytes;
}


static bool page_region_request_size(const uint64_t pages_num, uint64_t *size) {
    if (pages_num == 0 || pages_num > UINT64_MAX / MEMORY_PAGE_SIZE) {
        return false;
    }
    *size = pages_num * MEMORY_PAGE_SIZE;
    return true;
}
