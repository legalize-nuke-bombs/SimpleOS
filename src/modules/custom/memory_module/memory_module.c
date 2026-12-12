//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_runtime_context.h"
#include <efi.h>

#include "../../../lib/math.h"
#include "../../../lib/memory.h"
#include "../logger_module/logger_module.h"
#include "../panic_module/panic_module.h"


static void memory_module_on_start();
static void memory_module_on_stop();
const struct module_vtable memory_module_vtable = {
    .name = "memory",
    .on_start = memory_module_on_start,
    .on_stop = memory_module_on_stop,
};
struct memory_module {
    struct module base;
    uint64_t pages_nums[EfiMaxMemoryType + 1];
} memory_module;


static void memory_module_parse_memory_map();
static void memory_module_on_start() {
    memory_module_parse_memory_map();
}
static void memory_module_on_stop() {

}



static void memory_module_parse_memory_map() {
    const struct memory_map *map = &engine_get_runtime_context()->memory_map;

    if (map->size > MEMORY_MAP_BUFFER_SIZE) { PANIC(panic_code_memory_error, "Memory map overflow"); return; }
    if (map->descriptor_size == 0) { PANIC(panic_code_memory_error, "Memory map descriptor size is zero"); return; }
    if (map->descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) { PANIC(panic_code_memory_error, "Memory map descriptor size is unexpectedly small"); return;}

    for (uint64_t i = 0; i + map->descriptor_size <= map->size; i += map->descriptor_size) {
        EFI_MEMORY_DESCRIPTOR descriptor;
        memcpy(&descriptor, &map->buffer[i], sizeof(EFI_MEMORY_DESCRIPTOR));
        memory_module.pages_nums[descriptor.Type >= EfiMaxMemoryType ? EfiMaxMemoryType : descriptor.Type] += descriptor.NumberOfPages;
    }

    LOG(INFO, "Memory module found %llu memory descriptors (%llu bytes)", map->size / map->descriptor_size, map->size);
    for (uint32_t i = 0; i <= EfiMaxMemoryType; i++) {
        LOG(INFO, "Memory module type %u pages num: %llu", i, memory_module.pages_nums[i]);
    }
}