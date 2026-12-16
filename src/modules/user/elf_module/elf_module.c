//
// Created by nikita on 16.12.2026.
//

#include "elf_module.h"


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