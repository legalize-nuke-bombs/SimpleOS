//
// Created by nikita on 06.12.2026.
//

#include "filesystem_module.h"


static void filesystem_module_on_create();
static void filesystem_module_on_destroy();
const struct user_module_vtable filesystem_module_vtable = {
    .base.name = "filesystem",
    .base.on_create = filesystem_module_on_create,
    .base.on_destroy = filesystem_module_on_destroy
};
struct filesystem_module {
    struct user_module base;
} filesystem_module;


static void filesystem_module_on_create() {

}
static void filesystem_module_on_destroy() {

}


bool filesystem_module_get_file_size(char *path, uint64_t *size) {
    return false;
}
bool filesystem_module_read_file(char *path, void *buffer, const uint64_t len) {
    return false;
}