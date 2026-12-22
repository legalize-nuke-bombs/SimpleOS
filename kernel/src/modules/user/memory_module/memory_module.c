//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "core/engine.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include <shared/algorithms.h>
#include "page_region.h"
#include "mpage.h"
#include <shared/string.h>
#include "core/engine_boot_context.h"
#include "modules/core/api_module/api_module.h"
#include <shared/memory.h>
#include <shared/cpu.h>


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

    page_region uregions[USABLE_REGIONS_MAX_NUM];
    uint64_t uregions_num;

    uint64_t allocated_pages;
    uint64_t released_pages;
} memory_module;


static void memory_module_parse_memory_map();
static void memory_module_set_api(bool state);
static void memory_module_on_create() {
    memory_module_parse_memory_map();
    memory_module_set_api(true);
}
static void memory_module_on_destroy() {
    memory_module_set_api(false);
    if (memory_module.allocated_pages == memory_module.released_pages) {
        LOG(INFO, "Memory module stopped with no leaks detected (allocated %llu pages, released %llu pages)", memory_module.allocated_pages, memory_module.released_pages);
    }
    else {
        PANIC(memory_module_vtable.base.name,
            "Memory leak detected\nAllocated: %llu pages\nReleased: %llu pages",
            (unsigned long long)memory_module.allocated_pages, (unsigned long long)memory_module.released_pages);
    }
}



static int32_t memory_module_uregions_comparator(const void *a, const void *b) {
    const page_region *first = a;
    const page_region *second = b;
    return first->pages_num < second->pages_num ? 1 : (first->pages_num > second->pages_num ? -1 : 0);
}
static void memory_module_parse_memory_map() {
    const boot_memory_map *map = &engine_get_boot_context()->info->memory_map;

    if (map == NULL) { PANIC(memory_module_vtable.base.name, "Memory map is null"); return; }
    if (map->descriptors_num > BOOT_MEMORY_MAP_DESCRIPTORS_MAX_NUM) { PANIC(memory_module_vtable.base.name, "Memory map overflow"); return; }

    for (uint64_t i = 0; i < map->descriptors_num; i++) {
        const boot_memory_descriptor *descriptor = &map->descriptors[i];
        if (descriptor->type != BOOT_MEMORY_CONVENTIONAL) {
            continue;
        }
        if (memory_module.uregions_num >= USABLE_REGIONS_MAX_NUM) {
            LOG(WARN, "Memory usable regions array overflow. Region %llu with %llu pages will be skipped", descriptor->physical_start, descriptor->number_of_pages);
            continue;
        }
        uint64_t physical_start = descriptor->physical_start;
        uint64_t pages_num = descriptor->number_of_pages;
        if (physical_start == 0) {
            if (pages_num <= 1) {
                continue;
            }
            physical_start = MPAGE_SIZE;
            pages_num--;
        }

        if (!page_region_try_create(&memory_module.uregions[memory_module.uregions_num], (void*)physical_start, pages_num)) {
            continue;
        }
        LOG(INFO, "Page region created: addr=%llu pages_num=%llu", physical_start, pages_num);
        memory_module.uregions_num++;
    }

    if (memory_module.uregions_num == 0) {PANIC(memory_module_vtable.base.name, "No usable memory regions"); return;}

    qsort(memory_module.uregions, memory_module.uregions_num, sizeof(page_region), memory_module_uregions_comparator);

    LOG(INFO, "Memory %llu memory descriptors", map->descriptors_num);
    LOG(INFO, "Memory %llu usable regions (biggest %llu pages, smallest %llu pages)", memory_module.uregions_num, memory_module.uregions[0].pages_num, memory_module.uregions[memory_module.uregions_num - 1].pages_num);
}





void* memory_module_allocate_pages(const uint64_t pages_num, bool wipe) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    void *result = NULL;
    if (memory_module.uregions_num == 0 || pages_num == 0) {
        goto done;
    }
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        void *ptr = page_region_reserve_pages(region, pages_num);
        if (ptr == NULL) {
            continue;
        }
        const uint64_t size = page_region_allocated_size(region, ptr);
        memory_module.allocated_pages += size / MPAGE_SIZE;
        if (wipe) {
            memset(ptr, 0, size);
        }
        result = ptr;
        break;
    }

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool memory_module_free_pages(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (memory_module.uregions_num == 0 || ptr == NULL) {
        goto done;
    }

    const uint64_t addr = (uint64_t)ptr;
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        const uint64_t region_begin = page_region_begin(region);
        const uint64_t region_end = region_begin + page_region_size(region);
        if (addr < region_begin || addr >= region_end) {
            continue;
        }

        const uint64_t allocated_pages = page_region_allocated_size(region, ptr) / MPAGE_SIZE;
        if (allocated_pages == 0 || !page_region_free_pages(region, ptr, allocated_pages)) {
            goto done;
        }
        memory_module.released_pages += allocated_pages;
        result = true;
        break;
    }

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}



static void* API memory_module_api_allocate_pages(const uint64_t pages_num) {
    // Allocated memory for user processes always must be zeroed for security reasons
    return memory_module_allocate_pages(pages_num, true);
}
static void API memory_module_api_free_pages(void *ptr) {
    memory_module_free_pages(ptr);
}


static void memory_module_set_api(const bool state) {
    api *api = api_module_get_api();
    if (state) {
        api->memory_allocate_pages = memory_module_api_allocate_pages;
        api->memory_free_pages = memory_module_api_free_pages;
    }
    else {
        api->memory_allocate_pages = NULL;
        api->memory_free_pages = NULL;
    }
}