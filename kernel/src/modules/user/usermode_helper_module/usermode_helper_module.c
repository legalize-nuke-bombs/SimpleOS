//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "lib/string.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/api_module/api_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/disk_module/disk_module.h"


#define USERMODE_HELPER_TASKS_NUM 2


static void usermode_helper_module_on_create();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&disk_module, &scheduler_module, &heap_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;



static void usermode_helper_module_on_create() {
    const char* path = "hello_world.elf";
    file* file = disk_module_file_open((disk_path){.disk = 0, .path = path}, file_mode_read);
    if (file == NULL) {
        LOG(WARN, "Usermode helper module failed to open init script");
        return;
    }
    const uint64_t size = disk_module_file_size(file);
    if (size == 0) {
        LOG(WARN, "Usermode helper module init script is empty");
        disk_module_file_close(file);
        return;
    }
    uint8_t *data = MALLOC(size);
    if (data == NULL) {
        LOG(WARN, "Usermode helper module failed to allocate memory for init script");
        disk_module_file_close(file);
        return;
    }
    disk_module_file_read(file, size, data);
    disk_module_file_close(file);

    for (uint64_t i = 0; i < USERMODE_HELPER_TASKS_NUM; i++) {
        scheduler_module_register_task(path, data, size, false);
    }

    FREE(data);
}
