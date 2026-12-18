//
// Created by nikita on 06.12.2026.
//

#include "disk_module.h"
#include "modules/user/memory_module/memory_module.h"


static void disk_module_on_create();
static void disk_module_on_destroy();
const struct user_module_vtable disk_module_vtable = {
    .base.name = "disk",
    .base.on_create = disk_module_on_create,
    .base.on_destroy = disk_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct disk_module {
    struct user_module base;
} disk_module;


static void disk_module_on_create() {

}
static void disk_module_on_destroy() {

}