//
// Created by nikita on 06.12.2026.
//

#include "disk_module.h"
#include "disk_path.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tlist.h>
#include "filesystem.h"
#include "modules/user/disk_module/kfs/kfs.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/api_module/api_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"


TLIST_DEFINE(fs_list, filesystem*, MALLOC, FREE);


static void disk_module_on_create();
static void disk_module_on_destroy();
static void disk_module_set_api(bool state);
static void* API disk_module_api_file_open(const char *path);
static bool API disk_module_api_file_close(void *file);
static uint64_t API disk_module_api_file_read(void *file, uint64_t size, void *buffer);
static int64_t API disk_module_api_file_seek(void *file, int64_t offset, file_seek_origin origin);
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
    disk_module_set_api(true);
}
static void disk_module_on_destroy() {
    disk_module_set_api(false);

    for (int64_t i = (int64_t)fs_list_count(&disk_module.fss) - 1; i >= 0; i--) {
        filesystem *fs = *fs_list_get(&disk_module.fss, i);
        filesystem_destroy(fs);
    }
    fs_list_destroy(&disk_module.fss);
}

file* disk_module_file_open(const char *path, const file_mode mode) {
    disk_path parsed;
    if (!disk_path_parse(path, &parsed) || parsed.disk >= fs_list_count(&disk_module.fss)) {
        return NULL;
    }
    filesystem* fs = *fs_list_get(&disk_module.fss, parsed.disk);
    return filesystem_file_open(fs, parsed.path, mode);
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
int64_t disk_module_file_seek(file *file, const int64_t offset, const file_seek_origin origin) {
    return filesystem_file_seek(file, offset, origin);
}
const void* disk_module_file_direct_read(file *file) {
    return filesystem_file_direct_read(file);
}


static void disk_module_set_api(const bool state) {
    api *api = api_module_get_api();
    api->file_open = state ? disk_module_api_file_open : NULL;
    api->file_close = state ? disk_module_api_file_close : NULL;
    api->file_read = state ? disk_module_api_file_read : NULL;
    api->file_seek = state ? disk_module_api_file_seek : NULL;
}


static void* API disk_module_api_file_open(const char *path) {
    return disk_module_file_open(path, file_mode_read);
}
static bool API disk_module_api_file_close(void *file) {
    return disk_module_file_close(file);
}
static uint64_t API disk_module_api_file_read(void *file, const uint64_t size, void *buffer) {
    return disk_module_file_read(file, size, buffer);
}
static int64_t API disk_module_api_file_seek(void *file, const int64_t offset, const file_seek_origin origin) {
    return disk_module_file_seek(file, offset, origin);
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