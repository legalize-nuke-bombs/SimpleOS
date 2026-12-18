//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "../../../lib/string.h"
#include "../../core/logger_module/logger_module.h"
#include "modules/user/elf_module/elf_module.h"
#include "modules/user/filesystem_module/filesystem_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "modules/user/memory_module/mpage.h"
#include "modules/user/vfs_module/vfs_module.h"


#define USERMODE_HELPER_INIT_FILE "V:/demo.elf"


static void usermode_helper_module_on_start();
static void usermode_helper_module_on_stop();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_start = usermode_helper_module_on_start,
    .base.on_stop = usermode_helper_module_on_stop,
    MODULE_DEPS(&vfs_module, &memory_module, &elf_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;


static void usermode_helper_module_on_start() {
    LOG(INFO, "Usermode helper is trying to execute %s...", USERMODE_HELPER_INIT_FILE);

    uint64_t data_size;
    if (!filesystem_module_get_file_size(USERMODE_HELPER_INIT_FILE, &data_size)) {
        LOG(WARN, "Usermode helper failed to get %s size", USERMODE_HELPER_INIT_FILE);
        return;
    }
    const uint64_t data_paged_size = data_size / MPAGE_SIZE + (data_size % MPAGE_SIZE > 0);
    uint8_t *data = memory_module_reserve_pages(data_paged_size);
    if (data == NULL) {
        LOG(WARN, "Usermode helper failed to reserve memory for %s", USERMODE_HELPER_INIT_FILE);
        return;
    }
    if (!filesystem_module_read_file(USERMODE_HELPER_INIT_FILE, data, data_size)) {
        LOG(WARN, "Usermode helper failed to read init %s", USERMODE_HELPER_INIT_FILE);
        memory_module_free_pages(data, data_paged_size);
        return;
    }

    LOG(INFO, "%s execution result: %llu", USERMODE_HELPER_INIT_FILE, elf_module_execute(data, data_size));
    memory_module_free_pages(data, data_paged_size);
}
static void usermode_helper_module_on_stop() {

}