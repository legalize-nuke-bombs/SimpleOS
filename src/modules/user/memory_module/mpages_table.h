//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MPAGES_TABLE_H
#define SIMPLEOS_MPAGES_TABLE_H

#include "../../../lib/types.h"
#include "../../../lib/bitmap.h"

typedef struct {
    bitmap bitmap;
    uint64_t pages_num;

    uint64_t size;
    uint64_t paged_size;
} mpages_table;

bool mpages_table_try_create(mpages_table *this, void *buffer, uint64_t pages_num);
void mpages_table_destroy(const mpages_table *this);

void* mpages_table_reserve_pages(const mpages_table *this, uint64_t pages_num);
const void* mpages_table_empty_pages(const mpages_table *this, uint64_t pages_num);
bool mpages_table_free_pages(const mpages_table *this, void *buffer, uint64_t pages_num);

uint64_t mpages_table_begin(const mpages_table *this);
uint64_t mpages_table_size(const mpages_table *this);

#endif //SIMPLEOS_MPAGES_TABLE_H
