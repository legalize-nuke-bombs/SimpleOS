//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MPAGES_TABLE_H
#define SIMPLEOS_MPAGES_TABLE_H

#include "../../../lib/types.h"

void mpages_table_create(void *title, uint64_t title_size, uint64_t pages_num);
void mpages_table_destroy();

#endif //SIMPLEOS_MPAGES_TABLE_H
