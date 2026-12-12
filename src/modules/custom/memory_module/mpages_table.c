//
// Created by nikita on 12.12.2026.
//

#include "mpages_table.h"
#include "../../../lib/memory.h"
#include "mpage.h"
#include "../logger_module/logger_module.h"


bool mpages_table_try_create(mpages_table *this, void *buffer, const uint64_t pages_num) {
    LOG(INFO, "mpages_table creating attempt addr=%llu pages_num=%llu", buffer, pages_num);

    this->buffer = buffer;
    this->buffer_size = MPAGE_SIZE * pages_num;
    this->pages_num = pages_num;

    this->size = pages_num / 8 + (pages_num % 8 > 0);
    this->paged_size = this->size / MPAGE_SIZE + (this->size % MPAGE_SIZE > 0);
    if (this->paged_size * MPAGE_SIZE > this->buffer_size) {
        return false;
    }

    memset(buffer, 0, this->size);
    memset(buffer, 0b11111111, this->paged_size / 8 + (this->paged_size % 8 > 0));
    return true;
}
void mpages_table_destroy(mpages_table *this) {

}

