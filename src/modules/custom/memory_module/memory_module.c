//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_runtime_context.h"
#include <efi.h>

#include "mpage.h"
#include "../../../lib/math.h"
#include "../../../lib/memory.h"
#include "../logger_module/logger_module.h"
#include "../panic_module/panic_module.h"
#include "mregion.h"
#include "../../../lib/algorithms.h"
#include "mpages_table.h"


#define USABLE_REGIONS_MAX_NUM (1024)


static void memory_module_on_start();
static void memory_module_on_stop();
const struct module_vtable memory_module_vtable = {
    .name = "memory",
    .on_start = memory_module_on_start,
    .on_stop = memory_module_on_stop,
};
struct memory_module {
    struct module base;

    mregion uregions[USABLE_REGIONS_MAX_NUM];
    uint64_t uregions_num;
    uint64_t upages_num;
} memory_module;


static void memory_module_parse_memory_map();
static void memory_module_on_start() {
    memory_module_parse_memory_map();
    mpages_table_create((void*)memory_module.uregions[0].begin, memory_module.uregions[0].pages * MPAGE_SIZE, memory_module.upages_num);
}
static void memory_module_on_stop() {
    mpages_table_destroy();
}



static int32_t memory_module_uregions_comparator(const void *a, const void *b) {
    const mregion *first = a;
    const mregion *second = b;
    return first->pages < second->pages ? 1 : (first->pages > second->pages ? -1 : 0);
}
static void memory_module_parse_memory_map() {
    const struct memory_map *map = &engine_get_runtime_context()->memory_map;

    if (map->size > MEMORY_MAP_BUFFER_SIZE) { PANIC(panic_code_memory_error, "Memory map overflow"); return; }
    if (map->descriptor_size == 0) { PANIC(panic_code_memory_error, "Memory map descriptor size is zero"); return; }
    if (map->descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) { PANIC(panic_code_memory_error, "Memory map descriptor size is unexpectedly small"); return;}

    for (uint64_t i = 0; i + map->descriptor_size <= map->size; i += map->descriptor_size) {
        EFI_MEMORY_DESCRIPTOR descriptor;
        memcpy(&descriptor, &map->buffer[i], sizeof(EFI_MEMORY_DESCRIPTOR));

        if (descriptor.Type == EfiBootServicesData || descriptor.Type == EfiBootServicesCode || descriptor.Type == EfiConventionalMemory) {
            if (memory_module.uregions_num >= USABLE_REGIONS_MAX_NUM) { PANIC(panic_code_memory_error, "Usable regions array overflow"); return; }
            memory_module.uregions[memory_module.uregions_num++] = (mregion){
                .begin = descriptor.PhysicalStart,
                .pages = descriptor.NumberOfPages
            };
            memory_module.upages_num += descriptor.NumberOfPages;
        }
    }

    if (memory_module.uregions_num == 0) {PANIC(panic_code_memory_error, "No usable memory regions"); return;}

    qsort(memory_module.uregions, memory_module.uregions_num, sizeof(mregion), memory_module_uregions_comparator);

    LOG(INFO, "Memory module %llu memory descriptors (%llu bytes)", map->size / map->descriptor_size, map->size);
    LOG(INFO, "Memory module %llu usable regions %llu pages total (biggest %llu pages, smallest %llu pages)", memory_module.uregions_num, memory_module.upages_num, memory_module.uregions[0].pages, memory_module.uregions[memory_module.uregions_num - 1].pages);
}





void* memory_module_reserve_pages(uint64_t pages_num) {

}
void memory_module_free_pages(void *ptr) {

}