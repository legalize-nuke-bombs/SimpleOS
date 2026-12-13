//
// Created by nikita on 12.12.2026.
//

#include "mpages_table.h"
#include "../../../lib/memory.h"
#include "mpage.h"
#include "../../core/logger_module/logger_module.h"


bool mpages_table_try_create(mpages_table *this, void *buffer, const uint64_t pages_num) {
    LOG(INFO, "mpages_table creating attempt addr=%llu pages_num=%llu", buffer, pages_num);

    this->bitmap = (bitmap){
        .data = buffer,
        .size = MPAGE_SIZE * pages_num
    };
    this->pages_num = pages_num;

    this->size = pages_num / 8 + (pages_num % 8 > 0);
    this->paged_size = this->size / MPAGE_SIZE + (this->size % MPAGE_SIZE > 0);
    if (this->paged_size * MPAGE_SIZE > this->bitmap.size) {
        return false;
    }

    memset(buffer, 0, this->size);
    bitmap_set_range(&this->bitmap, 0, this->paged_size, true);
    return true;
}
void mpages_table_destroy(const mpages_table *this) {

}

static void* mpages_table_find_empty_pages(const mpages_table *this, const uint64_t pages_num, const bool mark_reserved) {
    uint64_t streak = 0;
    for (uint64_t i = this->paged_size; i < this->pages_num; i++) {
        if (bitmap_get(&this->bitmap, i)) {
            streak = 0;
        }
        else {
            streak++;
            if (streak == pages_num) {
                const uint64_t start = i - streak + 1;
                if (mark_reserved) {
                    bitmap_set_range(&this->bitmap, start, start + pages_num, true);
                }
                return this->bitmap.data + MPAGE_SIZE * start;
            }
        }
    }
    return NULL;
}
void* mpages_table_reserve_pages(const mpages_table *this, const uint64_t pages_num) {
    return mpages_table_find_empty_pages(this, pages_num, true);
}
const void* mpages_table_empty_pages(const mpages_table *this, const uint64_t pages_num) {
    return mpages_table_find_empty_pages(this, pages_num, false);
}
bool mpages_table_free_pages(const mpages_table *this, void *buffer, const uint64_t pages_num) {
    const uint64_t start = ((uint64_t)buffer - (uint64_t)this->bitmap.data) / MPAGE_SIZE;
    if (start < this->paged_size || pages_num > this->pages_num - start) {
        return false;
    }
    bitmap_set_range(&this->bitmap, start, start + pages_num, false);
    return true;
}


uint64_t mpages_table_begin(const mpages_table *this) {
    return (uint64_t)this->bitmap.data;
}
uint64_t mpages_table_size(const mpages_table *this) {
    return this->bitmap.size;
}