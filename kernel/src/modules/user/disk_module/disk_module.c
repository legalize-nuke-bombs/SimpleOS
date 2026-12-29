#include "disk_module.h"
#include "disk_path.h"
#include <shared/tlist.h>
#include <shared/limits.h>
#include "modules/user/disk_module/initramfs/initramfs.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>
#include "pipefs/pipefs.h"
#include "ramfs/ramfs.h"


TLIST_DEFINE(fs_list, filesystem*, heap_module_allocate, heap_module_free);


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
    open_files files;
    uint64_t files_counter;
} disk_module;


static void disk_module_add_fs(const filesystem_vtable *fs_vtable);
static open_file *disk_module_find_open_file(file_handle handle);

static void disk_module_on_create() {
    fs_list_create(&disk_module.fss);
    open_files_create(&disk_module.files);
    disk_module_add_fs(&initramfs_vtable);
    disk_module_add_fs(&pipefs_vtable);
    disk_module_add_fs(&ramfs_vtable);
}
static void disk_module_on_destroy() {
    open_files_iterator iterator = open_files_begin(&disk_module.files);
    open_file *open;
    while (open_files_next(&disk_module.files, &iterator, NULL, &open)) {
        filesystem_file_close(open->fs, open->file);
    }
    open_files_destroy(&disk_module.files);

    for (int64_t i = (int64_t)fs_list_count(&disk_module.fss) - 1; i >= 0; i--) {
        filesystem *fs = *fs_list_get(&disk_module.fss, i);
        filesystem_destroy(fs);
    }
    fs_list_destroy(&disk_module.fss);
}

file_handle disk_module_file_open(const char *path, const file_mode mode) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    file_handle result = FILE_HANDLE_INVALID;
    disk_path parsed;
    if (!file_mode_valid(mode) || !disk_path_parse(path, &parsed) || parsed.disk >= fs_list_count(&disk_module.fss) || disk_module.files_counter == UINT64_MAX) {
        goto done;
    }

    filesystem* fs = *fs_list_get(&disk_module.fss, parsed.disk);
    file *file = filesystem_file_open(fs, parsed.path, mode);
    if (file == NULL) {
        goto done;
    }

    const file_handle handle = disk_module.files_counter + 1;
    if (!open_files_try_add(&disk_module.files, &handle, (open_file){.fs = fs, .file = file, .references = 1})) {
        LOG(WARN, "Disk module failed to register open file: out of memory");
        filesystem_file_close(fs, file);
        goto done;
    }
    disk_module.files_counter = handle;
    result = handle;

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool disk_module_file_retain(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    open_file *open = disk_module_find_open_file(handle);
    const bool result = open != NULL && open->references < UINT64_MAX;
    if (result) {
        open->references++;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool disk_module_file_close(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    open_file *open = disk_module_find_open_file(handle);
    if (open == NULL) {
        cpu_interrupts_restore(interrupt_flags);
        return false;
    }
    if (open->references > 1) {
        open->references--;
        cpu_interrupts_restore(interrupt_flags);
        return true;
    }

    const bool result = filesystem_file_close(open->fs, open->file);
    if (result && !open_files_remove(&disk_module.files, &handle)) {
        PANIC(disk_module_vtable.base.name, "Failed to remove open file handle");
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

uint64_t disk_module_file_size(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const uint64_t result = open == NULL ? 0 : filesystem_file_size(open->fs, open->file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

uint64_t disk_module_file_read(const file_handle handle, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const uint64_t result = open == NULL ? 0 : filesystem_file_read(open->fs, open->file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
int64_t disk_module_file_write(const file_handle handle, const uint64_t size, const void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const int64_t result = open == NULL ? -1 : filesystem_file_write(open->fs, open->file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
int64_t disk_module_file_seek(const file_handle handle, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const int64_t result = open == NULL ? -1 : filesystem_file_seek(open->fs, open->file, offset, origin);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
const void* disk_module_file_direct_read(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const void *result = open == NULL ? NULL : filesystem_file_direct_read(open->fs, open->file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
void* disk_module_file_direct_write(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    void *result = open == NULL ? NULL : filesystem_file_direct_write(open->fs, open->file);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

static void disk_module_add_fs(const filesystem_vtable *fs_vtable) {
    if (fs_vtable == NULL) {
        LOG(WARN, "Disk module failed to add fs: fs_vtable is NULL");
        return;
    }
    const char* name = fs_vtable->name ? fs_vtable->name : "NULL";
    filesystem_init_context context = {
        .initramfs = &engine_get_boot_context()->info->initramfs,
    };

    if (!fs_list_add(&disk_module.fss, NULL)) {
        LOG(WARN, "Disk module failed to reserve space for %s", name);
        return;
    }
    filesystem *filesystem = filesystem_create(fs_vtable, &context);
    if (filesystem == NULL) {
        LOG(WARN, "Disk module failed to create %s", name);
        fs_list_pop_back(&disk_module.fss);
        return;
    }
    fs_list_set(&disk_module.fss, fs_list_count(&disk_module.fss) - 1, filesystem);
}

static open_file *disk_module_find_open_file(const file_handle handle) {
    if (handle == FILE_HANDLE_INVALID) {
        return NULL;
    }
    return open_files_get_ptr(&disk_module.files, &handle);
}



open_files* disk_module_get_open_files() {
    return &disk_module.files;
}
uint64_t disk_module_files_lifetime_count() {
    return disk_module.files_counter;
}