//
// Created by nikita on 16.12.2026.
//

#include "elf_module.h"

#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/api_module/api_module.h"


static void elf_module_on_create();
static void elf_module_on_destroy();
const struct user_module_vtable elf_module_vtable = {
    .base.name = "elf",
    .base.on_create = elf_module_on_create,
    .base.on_destroy = elf_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct elf_module {
    struct user_module base;
} elf_module;


static void elf_module_on_create() {

}
static void elf_module_on_destroy() {

}


typedef void (*elf_entry_point_t)(api *api) __attribute__((sysv_abi));

enum elf_status elf_module_execute(const uint8_t *script, const uint64_t script_size) {
    struct elf_image image;
    enum elf_status status = elf_image_open(&image, script, script_size, MPAGE_SIZE);
    if (status != elf_status_ok) {
        return status;
    }

    const uint64_t memory_size = elf_image_memory_size(&image);
    const uint64_t pages_num = memory_size / MPAGE_SIZE;
    uint8_t *memory = memory_module_reserve_pages(pages_num);
    if (memory == NULL) {
        return elf_status_memory_error;
    }

    status = elf_image_load(&image, memory);
    if (status != elf_status_ok) {
        memory_module_free_pages(memory, pages_num);
        return status;
    }

    void *entry_address = elf_image_entry_point(&image);
    const elf_entry_point_t entry_point = (elf_entry_point_t)entry_address;
    LOG(INFO, "Elf module executing image: base=%p entry=%p pages=%llu", memory, entry_address, pages_num);

    entry_point(api_module_get_api());

    if (!memory_module_free_pages(memory, pages_num)) {
        return elf_status_memory_error;
    }
    return elf_status_ok;
}
