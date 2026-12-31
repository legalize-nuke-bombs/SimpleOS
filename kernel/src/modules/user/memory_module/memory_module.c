//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "core/engine.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include <shared/algorithms.h>
#include "page_region.h"
#include <kernel/memory/page_size.h>
#include <shared/string.h>
#include "core/engine_boot_context.h"
#include <shared/memory.h>
#include <shared/cpu.h>


#define MEMORY_MODULE_REGIONS_MAX_NUM (1024)


static void memory_module_on_create();
static void memory_module_on_destroy();
const struct user_module_vtable memory_module_vtable = {
    .base.name = "memory",
    .base.on_create = memory_module_on_create,
    .base.on_destroy = memory_module_on_destroy
};
struct memory_module {
    struct user_module base;

    page_region uregions[MEMORY_MODULE_REGIONS_MAX_NUM];
    boot_memory_descriptor candidates[MEMORY_MODULE_REGIONS_MAX_NUM];
    uint64_t uregions_num;
    uint64_t total_all;

    uint64_t allocated_pages;
    uint64_t released_pages;
} memory_module;


static void memory_module_parse_memory_map();
static int32_t memory_module_descriptors_comparator(const void *a, const void *b);
static int32_t memory_module_uregions_comparator(const void *a, const void *b);
static uint64_t memory_module_allocation_size(void *ptr);
static uint64_t memory_module_free_pages_internal(void *ptr);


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


void* memory_module_allocate_pages(const uint64_t pages_num, const bool wipe) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    void *result = nullptr;
    uint64_t size = 0;
    if (memory_module.uregions_num == 0 || pages_num == 0) {
        goto done;
    }
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        page_region *region = &memory_module.uregions[i];
        result = page_region_reserve_pages(region, pages_num, &size);
        if (result == nullptr) {
            continue;
        }
        memory_module.allocated_pages += size / MEMORY_PAGE_SIZE;
        break;
    }

done:
    cpu_interrupts_restore(interrupt_flags);
    if (result != nullptr && wipe) {
        memset(result, 0, size);
    }
    return result;
}
bool memory_module_free_pages(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t freed_size = memory_module_free_pages_internal(ptr);
    cpu_interrupts_restore(interrupt_flags);
    return freed_size;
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
        const uint64_t extent_size = memory_module_free_pages_internal((void*)cursor);
        if (extent_size == 0) {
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
void memory_module_get_stats(uint64_t *used, uint64_t *total_available, uint64_t *total_all) {
    if (used == nullptr && total_available == nullptr && total_all == nullptr) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    uint64_t u = 0, available = 0;
    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        const page_region *region = &memory_module.uregions[i];
        u += page_region_used(region);
        available += page_region_size(region);
    }
    if (used != nullptr) {
        *used = u;
    }
    if (total_available != nullptr) {
        *total_available = available;
    }
    if (total_all != nullptr) {
        *total_all = memory_module.total_all;
    }
    cpu_interrupts_restore(interrupt_flags);
}


static int32_t memory_module_descriptors_comparator(const void *a, const void *b) {
    const boot_memory_descriptor *first = a;
    const boot_memory_descriptor *second = b;
    return first->physical_start < second->physical_start ? -1 : (first->physical_start > second->physical_start ? 1 : 0);
}
static int32_t memory_module_uregions_comparator(const void *a, const void *b) {
    const page_region *first = a;
    const page_region *second = b;
    return first->size < second->size ? 1 : (first->size > second->size ? -1 : 0);
}
static void memory_module_parse_memory_map() {
    const struct engine_boot_context *context = engine_get_boot_context();
    if (context == nullptr || context->info == nullptr) {
        PANIC(memory_module_vtable.base.name, "Boot context is null");
    }
    const boot_memory_map *map = &context->info->memory_map;
    if ((map->descriptors == nullptr && map->descriptors_num) || map->descriptors_num > MEMORY_MODULE_REGIONS_MAX_NUM) {
        PANIC(memory_module_vtable.base.name, "Invalid memory map");
    }

    uint64_t candidates_num = 0;
    uint64_t rejected_descriptors = 0;
    uint64_t empty_descriptors = 0;
    memory_module.total_all = 0;
    for (uint64_t i = 0; i < map->descriptors_num; i++) {
        const boot_memory_descriptor *descriptor = &map->descriptors[i];
        if (descriptor->number_of_pages > UINT64_MAX / MEMORY_PAGE_SIZE) {
            PANIC(memory_module_vtable.base.name, "Memory descriptor size overflows statistics");
        }
        const uint64_t descriptor_size = descriptor->number_of_pages * MEMORY_PAGE_SIZE;
        if (memory_module.total_all > UINT64_MAX - descriptor_size) {
            PANIC(memory_module_vtable.base.name, "Memory map size overflows statistics");
        }
        memory_module.total_all += descriptor_size;

        if (descriptor->type != boot_memory_conventional && descriptor->type != boot_memory_boot_services_code) {
            continue;
        }
        if (descriptor->number_of_pages == 0) {
            empty_descriptors++;
            continue;
        }
        if (descriptor->physical_start % MEMORY_PAGE_SIZE || descriptor->number_of_pages > UINT64_MAX / MEMORY_PAGE_SIZE) {
            LOG(WARN, "Memory descriptor rejected: addr=%llu pages=%llu", (unsigned long long)descriptor->physical_start, (unsigned long long)descriptor->number_of_pages);
            rejected_descriptors++;
            continue;
        }

        const uint64_t size = descriptor->number_of_pages * MEMORY_PAGE_SIZE;
        if (descriptor->physical_start > UINT64_MAX - size) {
            LOG(WARN, "Memory descriptor overflows address space: addr=%llu pages=%llu", (unsigned long long)descriptor->physical_start, (unsigned long long)descriptor->number_of_pages);
            rejected_descriptors++;
            continue;
        }
        memory_module.candidates[candidates_num++] = *descriptor;
    }
    qsort(memory_module.candidates, candidates_num, sizeof(boot_memory_descriptor), memory_module_descriptors_comparator);

    uint64_t merged_num = 0;
    for (uint64_t i = 0; i < candidates_num; i++) {
        boot_memory_descriptor current = memory_module.candidates[i];
        if (current.physical_start == 0) {
            if (current.number_of_pages <= 1) {
                empty_descriptors++;
                continue;
            }
            current.physical_start = MEMORY_PAGE_SIZE;
            current.number_of_pages--;
        }

        if (merged_num > 0) {
            boot_memory_descriptor *previous = &memory_module.candidates[merged_num - 1];
            const uint64_t previous_end = previous->physical_start + previous->number_of_pages * MEMORY_PAGE_SIZE;
            if (current.physical_start < previous_end) {
                PANIC(memory_module_vtable.base.name, "Overlapping usable memory descriptors");
            }
            if (current.physical_start == previous_end && current.type == previous->type) {
                previous->number_of_pages += current.number_of_pages;
                continue;
            }
        }
        memory_module.candidates[merged_num++] = current;
    }

    for (uint64_t i = 0; i < merged_num; i++) {
        const boot_memory_descriptor *descriptor = &memory_module.candidates[i];
        page_region *region = &memory_module.uregions[memory_module.uregions_num];
        if (!page_region_try_create(region, (void*)descriptor->physical_start, descriptor->number_of_pages)) {
            LOG(WARN, "Page region creation failed: addr=%llu pages=%llu", (unsigned long long)descriptor->physical_start, (unsigned long long)descriptor->number_of_pages);
            continue;
        }
        LOG(INFO, "Page region created: addr=%llu pages_num=%llu", (unsigned long long)descriptor->physical_start, (unsigned long long)descriptor->number_of_pages);
        memory_module.uregions_num++;
    }
    if (memory_module.uregions_num == 0) {
        PANIC(memory_module_vtable.base.name, "No usable memory regions");
    }

    qsort(memory_module.uregions, memory_module.uregions_num, sizeof(page_region), memory_module_uregions_comparator);
    LOG(INFO, "Memory %llu descriptors, %llu candidates, %llu merged regions (%llu rejected, %llu empty)", (unsigned long long)map->descriptors_num, (unsigned long long)candidates_num, (unsigned long long)merged_num, (unsigned long long)rejected_descriptors, (unsigned long long)empty_descriptors);
    LOG(INFO, "Memory %llu usable regions (biggest %llu pages, smallest %llu pages)", (unsigned long long)memory_module.uregions_num, (unsigned long long)(page_region_size(&memory_module.uregions[0]) / MEMORY_PAGE_SIZE), (unsigned long long)(page_region_size(&memory_module.uregions[memory_module.uregions_num - 1]) / MEMORY_PAGE_SIZE));
}


static uint64_t memory_module_allocation_size(void *ptr) {
    if (memory_module.uregions_num == 0 || ptr == nullptr) {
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
static uint64_t memory_module_free_pages_internal(void *ptr) {
    if (memory_module.uregions_num == 0 || ptr == nullptr) {
        return 0;
    }

    for (uint64_t i = 0; i < memory_module.uregions_num; i++) {
        page_region *region = &memory_module.uregions[i];
        const uint64_t region_begin = page_region_begin(region);
        const uint64_t region_end = region_begin + page_region_size(region);
        if ((uint64_t)ptr < region_begin || (uint64_t)ptr >= region_end) {
            continue;
        }

        const uint64_t freed_size = page_region_free_pages(region, ptr);
        if (freed_size == 0) {
            return 0;
        }
        memory_module.released_pages += freed_size / MEMORY_PAGE_SIZE;
        return freed_size;
    }
    return 0;
}
