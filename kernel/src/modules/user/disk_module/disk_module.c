//
// Created by nikita on 06.12.2026.
//

#include "disk_module.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tlist.h>
#include "filesystem.h"
#include "modules/user/disk_module/kfs/kfs.h"
#include "modules/core/logger_module/logger_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"


TLIST_DEFINE(fs_list, filesystem*, MALLOC, FREE);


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
    fs_list fss;
} disk_module;


static void disk_module_add_kfs();
static void disk_module_on_create() {
    fs_list_create(&disk_module.fss);
    disk_module_add_kfs();
}
static void disk_module_on_destroy() {
    for (int64_t i = (int64_t)fs_list_count(&disk_module.fss) - 1; i >= 0; i--) {
        filesystem *fs = *fs_list_get(&disk_module.fss, i);
        filesystem_destroy(fs);
    }
    fs_list_destroy(&disk_module.fss);
}

file* disk_module_file_open(const disk_path disk_path, const file_mode mode) {
    if (disk_path.disk >= fs_list_count(&disk_module.fss)) {
        return NULL;
    }
    filesystem* fs = *fs_list_get(&disk_module.fss, disk_path.disk);
    return filesystem_file_open(fs, disk_path.path, mode);
}
bool disk_module_file_close(file *file) {
    return filesystem_file_close(file);
}

uint64_t disk_module_file_size(file *file) {
    return filesystem_file_size(file);
}

uint64_t disk_module_file_read(file *file, const uint64_t size, void *buffer) {
    return filesystem_file_read(file, size, buffer);
}
const void* disk_module_file_direct_read(file *file) {
    return filesystem_file_direct_read(file);
}


static void disk_module_add_kfs() {
    filesystem_init_context context = {
        .ram_fs = &engine_get_boot_context()->info->ram_fs,
    };
    if (!fs_list_add(&disk_module.fss, NULL)) {
        LOG(WARN, "Disk module failed to reserve space for kernel file system");
        return;
    }
    filesystem *filesystem = filesystem_create(&kfs_vtable, &context);
    if (filesystem == NULL) {
        LOG(WARN, "Disk module failed to create kernel file system");
        fs_list_pop_back(&disk_module.fss);
        return;
    }
    fs_list_set(&disk_module.fss, fs_list_count(&disk_module.fss) - 1, filesystem);
}