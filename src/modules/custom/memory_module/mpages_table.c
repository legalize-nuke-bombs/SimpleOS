//
// Created by nikita on 12.12.2026.
//

#include "mpages_table.h"
#include "../panic_module/panic_module.h"
#include "../../../lib/memory.h"
#include "mpage.h"


static struct {
    void *title;
    uint64_t title_size;
    uint64_t pages_num;

    uint64_t size;
    uint64_t paged_size;
} mpages_table;


void mpages_table_create(void *title, const uint64_t title_size, const uint64_t pages_num) {
    mpages_table.title = title;
    mpages_table.title_size = title_size;
    mpages_table.pages_num = pages_num;

    mpages_table.size = pages_num / 8 + (pages_num % 8 > 0);
    mpages_table.paged_size = mpages_table.size / MPAGE_SIZE + (mpages_table.size % MPAGE_SIZE > 0);
    if (mpages_table.paged_size * MPAGE_SIZE > title_size) { PANIC(panic_code_memory_error, "Not enough memory to create pages_table"); return; }

    memset(title, 0, mpages_table.size);
    memset(title, 0b11111111, mpages_table.paged_size / 8 + (mpages_table.paged_size % 8 > 0));
}
void mpages_table_destroy() {

}

