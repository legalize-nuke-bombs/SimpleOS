//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_ELF_MODULE_H
#define SIMPLEOS_ELF_MODULE_H

#include "../../user_module.h"
#include "libelf/elf.h"

extern const struct user_module_vtable elf_module_vtable;
extern struct elf_module elf_module;

struct elf_loaded_image {
    void *entry;
    void *memory;
    uint64_t pages_num;
};

enum elf_status elf_module_load(const uint8_t *script, uint64_t script_size, struct elf_loaded_image *loaded);
bool elf_module_unload(const struct elf_loaded_image *loaded);

#endif //SIMPLEOS_ELF_MODULE_H
