//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_runtime_context.h"
#include <efi.h>
#include "../../../lib/memory.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/panic_module/panic_module.h"
#include "../../../lib/algorithms.h"
#include "mpages_table.h"
#include "../../../lib/string.h"
#include "modules/core/api_module/api_module.h"


#define USABLE_REGIONS_MAX_NUM (1024)


static void memory_module_on_create();
static void memory_module_on_destroy();
const struct user_module_vtable memory_module_vtable = {
    .base.name = "memory",
    .base.on_create = memory_module_on_create,
    .base.on_destroy = memory_module_on_destroy
};
struct memory_module {
    struct user_module base;

    mpages_table uregions[USABLE_REGIONS_MAX_NUM];
    uint64_t uregions_num;

    uint64_t allocated_pages;
    uint64_t released_pages;
} memory_module;


static void* API memory_module_api_reserve_pages(const uint64_t pages_num) {
    return memory_module_reserve_pages(pages_num);
}
static bool API memory_module_api_free_pages(void *ptr, const uint64_t pages_num) {
    return memory_module_free_pages(ptr, pages_num);
}


static void memory_module_parse_memory_map();
static void memory_module_on_create() {
    memory_module_parse_memory_map();

    api *api = api_module_get_api();
    api->memory_reserve_pages = memory_module_api_reserve_pages;
    api->memory_free_pages = memory_module_api_free_pages;
}
static void memory_module_on_destroy() {
    api *api = api_module_get_api();
    api->memory_reserve_pages = NULL;
    api->memory_free_pages = NULL;

    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        mpages_table_destroy(&memory_module.uregions[i]);
    }
    if (memory_module.allocated_pages == memory_module.released_pages) {
        LOG(INFO, "Memory module stopped with no leaks detected (allocated %llu pages, released %llu pages)", memory_module.allocated_pages, memory_module.released_pages);
    }
    else {
        char buffer[1024];
        snprintf(buffer, sizeof(buffer), "Memory leak detected\nAllocated: %llu pages\nReleased: %llu pages", memory_module.allocated_pages, memory_module.released_pages);
        PANIC(memory_module_vtable.base.name, buffer);
    }
}



static int32_t memory_module_uregions_comparator(const void *a, const void *b) {
    const mpages_table *first = a;
    const mpages_table *second = b;
    return first->pages_num < second->pages_num ? 1 : (first->pages_num > second->pages_num ? -1 : 0);
}
static void memory_module_parse_memory_map() {
    const struct memory_map *map = &engine_get_runtime_context()->memory_map;

    if (map->size > MEMORY_MAP_BUFFER_SIZE) { PANIC(memory_module_vtable.base.name, "Memory map overflow"); return; }
    if (map->descriptor_size == 0) { PANIC(memory_module_vtable.base.name, "Memory map descriptor size is zero"); return; }
    if (map->descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) { PANIC(memory_module_vtable.base.name, "Memory map descriptor size is unexpectedly small"); return;}

    for (uint64_t i = 0; i + map->descriptor_size <= map->size; i += map->descriptor_size) {
        EFI_MEMORY_DESCRIPTOR descriptor;
        memcpy(&descriptor, &map->buffer[i], sizeof(EFI_MEMORY_DESCRIPTOR));

        if (descriptor.Type != EfiConventionalMemory) {
            continue;
        }
        if (memory_module.uregions_num >= USABLE_REGIONS_MAX_NUM) {
            LOG(WARN, "Memory usable regions array overflow. Region %llu with %llu pages will be skipped", descriptor.PhysicalStart, descriptor.NumberOfPages);
            continue;
        }
        if (!mpages_table_try_create(&memory_module.uregions[memory_module.uregions_num], (void*)descriptor.PhysicalStart, descriptor.NumberOfPages)) {
            continue;
        }
        memory_module.uregions_num++;
    }

    if (memory_module.uregions_num == 0) {PANIC(memory_module_vtable.base.name, "No usable memory regions"); return;}

    qsort(memory_module.uregions, memory_module.uregions_num, sizeof(mpages_table), memory_module_uregions_comparator);

    LOG(INFO, "Memory %llu memory descriptors (%llu bytes)", map->size / map->descriptor_size, map->size);
    LOG(INFO, "Memory %llu usable regions (biggest %llu pages, smallest %llu pages)", memory_module.uregions_num, memory_module.uregions[0].pages_num, memory_module.uregions[memory_module.uregions_num - 1].pages_num);
}





void* memory_module_reserve_pages(const uint64_t pages_num) {
    if (memory_module.uregions_num == 0 || pages_num == 0) {
        return NULL;
    }
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const mpages_table *mpages = &memory_module.uregions[i];
        void *ptr = mpages_table_reserve_pages(mpages, pages_num);
        if (ptr) {
            memory_module.allocated_pages += pages_num;
            return ptr;
        }
    }
    return NULL;
}
const void* memory_module_empty_pages(const uint64_t pages_num) {
    if (memory_module.uregions_num == 0 || pages_num == 0) {
        return NULL;
    }
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const mpages_table *mpages = &memory_module.uregions[i];
        const void *ptr = mpages_table_empty_pages(mpages, pages_num);
        if (ptr) {
            return ptr;
        }
    }
    return NULL;
}
bool memory_module_free_pages(void *ptr, const uint64_t pages_num) {
    if (memory_module.uregions_num == 0 || ptr == NULL || pages_num == 0) {
        return false;
    }
    const uint64_t addr = (uint64_t)ptr;
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const mpages_table *mpages = &memory_module.uregions[i];
        const uint64_t mpages_begin = mpages_table_begin(mpages);
        const uint64_t mpages_end = mpages_table_begin(mpages) + mpages_table_size(mpages);
        if (addr >= mpages_begin && addr < mpages_end) {
            if (mpages_table_free_pages(mpages, ptr, pages_num)) {
                memory_module.released_pages += pages_num;
                return true;
            }
            return false;
        }
    }
    return false;
}