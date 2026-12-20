//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include <shared/string.h>
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/api_module/api_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/disk_module/disk_module.h"


#define USERMODE_HELPER_TASKS_NUM 1


static void usermode_helper_module_on_create();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&disk_module, &scheduler_module, &config_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;



static void usermode_helper_module_on_create() {
    const char* path;
    if (config_module_get_string("init", "init.elf", &path) != setting_status_ok) {
        LOG(WARN, "Usermode helper module failed to find init setting, fallback to %s", path);
    }

    file* file = disk_module_file_open((disk_path){.disk = 0, .path = path}, file_mode_read);
    if (file == NULL) {
        LOG(WARN, "Usermode helper module failed to open %s", path);
        return;
    }

    const uint64_t size = disk_module_file_size(file);
    if (size == 0) {
        LOG(WARN, "Usermode helper module %s is empty", path);
        disk_module_file_close(file);
        return;
    }

    const void *data = disk_module_file_direct_read(file);
    if (data == NULL) {
        LOG(WARN, "Usermode helper module failed to read %s", path);
        disk_module_file_close(file);
        return;
    }

    for (uint64_t i = 0; i < USERMODE_HELPER_TASKS_NUM; i++) {
        scheduler_module_register_task(path, data, size, false);
    }

    disk_module_file_close(file);
}
