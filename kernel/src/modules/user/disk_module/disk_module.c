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
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>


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

file* disk_module_file_open(const char *path, const file_mode mode) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    file *result = NULL;
    disk_path parsed;
    if (!disk_path_parse(path, &parsed) || parsed.disk >= fs_list_count(&disk_module.fss)) {
        goto done;
    }
    filesystem* fs = *fs_list_get(&disk_module.fss, parsed.disk);
    result = filesystem_file_open(fs, parsed.path, mode);

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool disk_module_file_close(file *file) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = filesystem_file_close(file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

uint64_t disk_module_file_size(file *file) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t result = filesystem_file_size(file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

uint64_t disk_module_file_read(file *file, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t result = filesystem_file_read(file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool disk_module_file_write(file *file, const uint64_t size, const void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = filesystem_file_write(file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
int64_t disk_module_file_seek(file *file, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const int64_t result = filesystem_file_seek(file, offset, origin);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
const void* disk_module_file_direct_read(file *file) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const void *result = filesystem_file_direct_read(file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

static void disk_module_add_kfs() {
    filesystem_init_context context = {
        .initramfs = &engine_get_boot_context()->info->initramfs,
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