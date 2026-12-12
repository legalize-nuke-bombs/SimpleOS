//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MPAGES_TABLE_H
#define SIMPLEOS_MPAGES_TABLE_H

#include "../../../lib/types.h"

typedef struct {
    void *buffer;
    uint64_t buffer_size;
    uint64_t pages_num;

    uint64_t size;
    uint64_t paged_size;
} mpages_table;

bool mpages_table_try_create(mpages_table *this, void *buffer, uint64_t pages_num);
void mpages_table_destroy(mpages_table *this);

#endif //SIMPLEOS_MPAGES_TABLE_H
