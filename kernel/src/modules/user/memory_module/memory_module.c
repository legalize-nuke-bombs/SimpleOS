//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "core/engine.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include <shared/algorithms.h>
#include <shared/limits.h>
#include "page_region.h"
#include <kernel/mpage.h>
#include <shared/string.h>
#include "core/engine_boot_context.h"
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
static void memory_module_on_create() {
    memory_module_parse_memory_map();
}
static void memory_module_on_destroy() {
    if (memory_module.allocated_pages == memory_module.released_pages) {
        LOG(INFO, "Memory module stopped with no leaks detected (allocated %llu pages, released %llu pages)", (unsigned long long)memory_module.allocated_pages, (unsigned long long)memory_module.released_pages);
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

    if (map == NULL || (map->descriptors == NULL && map->descriptors_num != 0)) {
        PANIC(memory_module_vtable.base.name, "Memory map is null");
    }

    for (uint64_t i = 0; i < map->descriptors_num; i++) {
        const boot_memory_descriptor *descriptor = &map->descriptors[i];
        if (descriptor->type != boot_memory_conventional && descriptor->type != boot_memory_boot_services_code) {
            continue;
        }
        if (memory_module.uregions_num >= USABLE_REGIONS_MAX_NUM) {
            LOG(WARN, "Memory usable regions array overflow. Region %llu with %llu pages will be skipped", (unsigned long long)descriptor->physical_start, (unsigned long long)descriptor->number_of_pages);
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
        LOG(INFO, "Page region created: addr=%llu pages_num=%llu", (unsigned long long)physical_start, (unsigned long long)pages_num);
        memory_module.uregions_num++;
    }

    if (memory_module.uregions_num == 0) {
        PANIC(memory_module_vtable.base.name, "No usable memory regions");
    }

    qsort(memory_module.uregions, memory_module.uregions_num, sizeof(page_region), memory_module_uregions_comparator);

    LOG(INFO, "Memory %llu memory descriptors", (unsigned long long)map->descriptors_num);
    LOG(INFO, "Memory %llu usable regions (biggest %llu pages, smallest %llu pages)", (unsigned long long)memory_module.uregions_num, (unsigned long long)memory_module.uregions[0].pages_num, (unsigned long long)memory_module.uregions[memory_module.uregions_num - 1].pages_num);
}





static uint64_t memory_module_allocation_size(void *ptr);
static bool memory_module_free_pages_internal(void *ptr);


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
    const bool result = memory_module_free_pages_internal(ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool memory_module_free_pages_range(void *ptr, const uint64_t size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (size == 0) {
        goto done;
    }

    uint64_t cursor = (uint64_t)ptr;
    uint64_t remaining = size;
    while (remaining > 0) {
        const uint64_t extent_size = memory_module_allocation_size((void*)cursor);
        if (extent_size == 0 || extent_size > remaining || cursor > UINT64_MAX - extent_size) {
            goto done;
        }
        cursor += extent_size;
        remaining -= extent_size;
    }

    cursor = (uint64_t)ptr;
    remaining = size;
    while (remaining > 0) {
        const uint64_t extent_size = memory_module_allocation_size((void*)cursor);
        if (!memory_module_free_pages_internal((void*)cursor)) {
            PANIC(memory_module_vtable.base.name, "Failed to release a validated page range");
        }
        cursor += extent_size;
        remaining -= extent_size;
    }
    result = true;

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
uint64_t memory_module_get_allocation_size(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t result = memory_module_allocation_size(ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static uint64_t memory_module_allocation_size(void *ptr) {
    if (memory_module.uregions_num == 0 || ptr == NULL) {
        return 0;
    }

    const uint64_t addr = (uint64_t)ptr;
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        const uint64_t region_begin = page_region_begin(region);
        const uint64_t region_end = region_begin + page_region_size(region);
        if (addr >= region_begin && addr < region_end) {
            return page_region_allocated_size(region, ptr);
        }
    }
    return 0;
}
static bool memory_module_free_pages_internal(void *ptr) {
    const uint64_t size = memory_module_allocation_size(ptr);
    if (size == 0) {
        return false;
    }

    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        const uint64_t region_begin = page_region_begin(region);
        const uint64_t region_end = region_begin + page_region_size(region);
        if ((uint64_t)ptr < region_begin || (uint64_t)ptr >= region_end) {
            continue;
        }

        const uint64_t allocated_pages = size / MPAGE_SIZE;
        if (!page_region_free_pages(region, ptr, allocated_pages)) {
            return false;
        }
        memory_module.released_pages += allocated_pages;
        return true;
    }
    return false;
}


void memory_module_get_stats(uint64_t *used, uint64_t *total) {
    if (used == NULL && total == NULL) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    uint64_t u = 0, t = 0;
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        u += page_region_used(region);
        t += page_region_size(region);
    }
    if (used != NULL) {
        *used = u;
    }
    if (total != NULL) {
        *total = t;
    }
    cpu_interrupts_restore(interrupt_flags);
}