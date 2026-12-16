//
// Created by nikita on 16.12.2026.
//

#include "elf_module.h"

#include "libelf/elf.h"


static void elf_module_on_create();
static void elf_module_on_destroy();
const struct user_module_vtable elf_module_vtable = {
    .base.name = "elf",
    .base.on_create = elf_module_on_create,
    .base.on_destroy = elf_module_on_destroy,
};
struct elf_module {
    struct user_module base;
} elf_module;


static void elf_module_on_create() {

}
static void elf_module_on_destroy() {

}




typedef void (*elf_entry_point_t)() __attribute__((sysv_abi));

enum elf_status elf_module_execute(const uint8_t *script, const uint64_t script_size) {
    elf_t elf;
    if (elf_newFile(script, script_size, &elf) < 0) {
        return elf_status_new_file_error;
    }
    if (elf_loadFile(&elf, PHYSICAL) < 0) {
        return elf_status_load_file_error;
    }

    elf_entry_point_t entry_point = (elf_entry_point_t)elf_getEntryPoint(&elf);
    entry_point();

    return elf_status_ok;
}