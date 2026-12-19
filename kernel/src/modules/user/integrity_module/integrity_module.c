//
// Created by nikita on 19.12.2026.
//

#include "integrity_module.h"
#include "../../core/panic_module/panic_module.h"
#include "../disk_module/disk_module.h"


static void integrity_module_on_create();
static void integrity_module_on_destroy();
const struct user_module_vtable integrity_module_vtable = {
    .base.name = "integrity",
    .base.on_create = integrity_module_on_create,
    .base.on_destroy = integrity_module_on_destroy,
    MODULE_DEPS(&disk_module)
};
struct integrity_module {

} integrity_module;


static void integrity_module_on_create() {
    file* f = disk_module_file_open((disk_path){.disk = 0, .path = "signatures.txt"}, file_mode_read);
    if (f == NULL) {
        PANIC(integrity_module_vtable.base.name, "Integrity module failed to find signatures file");
        return;
    }
    const uint64_t f_size = disk_module_file_size(f);
    if (f_size == 0) {
        PANIC(integrity_module_vtable.base.name, "Integrity module detected empty signatures file");
        return;
    }
    disk_module_file_close(f);
}
static void integrity_module_on_destroy() {

}


struct integrity_result integrity_module_check(const void *content, uint64_t content_size) {
    return (struct integrity_result){
    };
}