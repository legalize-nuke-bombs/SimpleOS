//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "../../../lib/string.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/api_module/api_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "../../../lib/elf/elf.h"
#include "../heap_module/heap_module.h"
#include "../memory_module/mpage.h"
#include "modules/user/disk_module/disk_module.h"


#define USERMODE_HELPER_TASKS_NUM 2


static void usermode_helper_module_on_create();
static void *usermode_helper_module_allocate(uint64_t size);
static bool usermode_helper_module_free(void *memory, uint64_t size);
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&disk_module, &scheduler_module, &heap_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;


static void *usermode_helper_module_allocate(const uint64_t size) {
    return MALLOC(size);
}
static bool usermode_helper_module_free(void *memory, const uint64_t size) {
    (void)size;
    FREE(memory);
    return true;
}


static void usermode_helper_module_on_create() {
    file* file = disk_module_file_open((disk_path){.disk = 0, .path = "hello_world.elf"}, file_mode_read);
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

    const struct elf_allocator allocator = {
        .allocate = usermode_helper_module_allocate,
        .free = usermode_helper_module_free,
    };
    for (uint64_t i = 0; i < USERMODE_HELPER_TASKS_NUM; i++) {
        struct elf_image image;
        const enum elf_status status = elf_image_create(&image, data, size, MPAGE_SIZE, allocator);
        if (status != elf_status_ok) {
            LOG(WARN, "Usermode helper module unable to load init task %llu: %llu", i, status);
            continue;
        }
        scheduler_module_capture_task(image);
    }

    FREE(data);
}
