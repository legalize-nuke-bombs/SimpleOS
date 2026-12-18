//
// Created by nikita on 16.12.2026.
//

#include "elf_module.h"

#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"
#include "../../core/logger_module/logger_module.h"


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


enum elf_status elf_module_load(const uint8_t *script, const uint64_t script_size, struct elf_loaded_image *loaded) {
    if (loaded == NULL) {
        return elf_status_invalid_image;
    }
    *loaded = (struct elf_loaded_image){0};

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

    *loaded = (struct elf_loaded_image){
        .entry = elf_image_entry_point(&image),
        .memory = memory,
        .pages_num = pages_num,
    };
    LOG(INFO, "Elf module loaded image: base=%p entry=%p pages=%llu", memory, loaded->entry, pages_num);
    return elf_status_ok;
}

bool elf_module_unload(const struct elf_loaded_image *loaded) {
    if (loaded == NULL) {
        return false;
    }
    return memory_module_free_pages(loaded->memory, loaded->pages_num);
}
