#include "disk_module.h"
#include "disk_path.h"
#include "filesystem.h"
#include "initramfs/initramfs.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>


#define DISK_MODULE_FS_COUNT 26


static void disk_module_on_create();
static void disk_module_on_destroy();
const struct user_module_vtable disk_module_vtable = {
    .base.name = "disk",
    .base.on_create = disk_module_on_create,
    .base.on_destroy = disk_module_on_destroy,
    MODULE_DEPS(&heap_module)
};
struct disk_module {
    struct user_module base;
    filesystem *fss[DISK_MODULE_FS_COUNT];
} disk_module;


static void disk_module_add_fs(uint64_t index, const filesystem_vtable *fs_vtable);


static void disk_module_on_create() {
    for (uint64_t i = 0; i < DISK_MODULE_FS_COUNT; i++) {
        disk_module.fss[i] = nullptr;
    }
    disk_module_add_fs(0, &initramfs_vtable);
}
static void disk_module_on_destroy() {
    for (uint64_t i = 0; i < DISK_MODULE_FS_COUNT; i++) {
        filesystem_destroy(disk_module.fss[i]);
        disk_module.fss[i] = nullptr;
    }
}

// TODO: Reduce interrupt-disabled file I/O latency.
file* disk_module_file_open(const char *path, const file_mode mode, file_error *error) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    file *result = nullptr;
    file_error open_error = file_error_invalid_argument;
    disk_path parsed;
    if (!disk_path_parse(path, &parsed)) {
        goto done;
    }
    if (parsed.disk >= DISK_MODULE_FS_COUNT) {
        open_error = file_error_not_found;
        goto done;
    }

    filesystem *fs = disk_module.fss[parsed.disk];
    if (fs == nullptr) {
        open_error = file_error_not_found;
        goto done;
    }
    result = filesystem_file_open(fs, parsed.path, mode, &open_error);

done:
    cpu_interrupts_restore(interrupt_flags);
    if (error) {
        *error = result ? file_error_ok : open_error;
    }
    return result;
}

static void disk_module_add_fs(const uint64_t index, const filesystem_vtable *fs_vtable) {
    if (index >= DISK_MODULE_FS_COUNT || fs_vtable == nullptr) {
        LOG(WARN, "Disk module failed to add fs: invalid registration");
        return;
    }
    const char* name = fs_vtable->name ? fs_vtable->name : "nullptr";
    filesystem_init_context context = {
        .initramfs = &engine_get_boot_context()->info->initramfs,
    };

    filesystem *filesystem = filesystem_create(fs_vtable, &context);
    if (filesystem == nullptr) {
        LOG(WARN, "Disk module failed to create %s", name);
        return;
    }
    disk_module.fss[index] = filesystem;
}
