#include "disk_module.h"
#include "disk_path.h"
#include "filesystem.h"
#include "initramfs/initramfs.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>
#include <shared/hash.h>
#include <shared/limits.h>
#include <shared/tdict.h>


#define DISK_MODULE_FS_COUNT 26

typedef struct open_file {
    filesystem *fs;
    file *file;
    uint64_t references;
} open_file;
static uint64_t open_files_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool open_files_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(open_files, uint64_t, open_file, open_files_hash_fn, open_files_equals_fn, heap_module_allocate, heap_module_free);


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
    open_files files;
    uint64_t files_counter;
} disk_module;


static void disk_module_add_fs(uint64_t index, const filesystem_vtable *fs_vtable);
static open_file *disk_module_find_open_file(file_handle handle);

static void disk_module_on_create() {
    for (uint64_t i = 0; i < DISK_MODULE_FS_COUNT; i++) {
        disk_module.fss[i] = NULL;
    }
    open_files_create(&disk_module.files);
    disk_module_add_fs(0, &initramfs_vtable);
}
static void disk_module_on_destroy() {
    open_files_iterator iterator = open_files_begin(&disk_module.files);
    open_file *open;
    while (open_files_next(&disk_module.files, &iterator, NULL, &open)) {
        filesystem_file_close(open->fs, open->file);
    }
    open_files_destroy(&disk_module.files);

    for (uint64_t i = 0; i < DISK_MODULE_FS_COUNT; i++) {
        filesystem_destroy(disk_module.fss[i]);
        disk_module.fss[i] = NULL;
    }
}

// TODO: Reduce interrupt-disabled file I/O latency.
int64_t disk_module_file_open(const char *path, const file_mode mode) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    int64_t result = file_error_invalid_argument;
    disk_path parsed;
    if (!disk_path_parse(path, &parsed)) {
        goto done;
    }
    if (parsed.disk >= DISK_MODULE_FS_COUNT) {
        result = file_error_not_found;
        goto done;
    }
    if (disk_module.files_counter >= INT64_MAX) {
        result = file_error_no_resources;
        goto done;
    }

    filesystem* fs = disk_module.fss[parsed.disk];
    if (fs == NULL) {
        result = file_error_not_found;
        goto done;
    }
    file_error open_error = file_error_unsupported;
    file *file = filesystem_file_open(fs, parsed.path, mode, &open_error);
    if (file == NULL) {
        result = open_error;
        goto done;
    }

    const file_handle handle = disk_module.files_counter + 1;
    if (!open_files_try_add(&disk_module.files, &handle, (open_file){.fs = fs, .file = file, .references = 1})) {
        LOG(WARN, "Disk module failed to register open file: out of memory");
        filesystem_file_close(fs, file);
        result = file_error_memory;
        goto done;
    }
    disk_module.files_counter = handle;
    result = (int64_t)handle;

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

    filesystem *fs = open->fs;
    file *file = open->file;
    if (!open_files_remove(&disk_module.files, &handle)) {
        PANIC(disk_module_vtable.base.name, "Failed to remove open file handle");
    }
    filesystem_file_close(fs, file);
    cpu_interrupts_restore(interrupt_flags);
    return true;
}

int64_t disk_module_file_size(const file_handle handle) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    int64_t result = file_error_bad_descriptor;
    if (open != NULL) {
        const uint64_t size = filesystem_file_size(open->fs, open->file);
        result = size > INT64_MAX ? file_error_io : (int64_t)size;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

int64_t disk_module_file_read(const file_handle handle, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const int64_t result = open == NULL ? file_error_bad_descriptor : filesystem_file_read(open->fs, open->file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
int64_t disk_module_file_write(const file_handle handle, const uint64_t size, const void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const int64_t result = open == NULL ? file_error_bad_descriptor : filesystem_file_write(open->fs, open->file, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
int64_t disk_module_file_seek(const file_handle handle, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const open_file *open = disk_module_find_open_file(handle);
    const int64_t result = open == NULL ? file_error_bad_descriptor : filesystem_file_seek(open->fs, open->file, offset, origin);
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

static void disk_module_add_fs(const uint64_t index, const filesystem_vtable *fs_vtable) {
    if (index >= DISK_MODULE_FS_COUNT || fs_vtable == NULL) {
        LOG(WARN, "Disk module failed to add fs: invalid registration");
        return;
    }
    const char* name = fs_vtable->name ? fs_vtable->name : "NULL";
    filesystem_init_context context = {
        .initramfs = &engine_get_boot_context()->info->initramfs,
    };

    filesystem *filesystem = filesystem_create(fs_vtable, &context);
    if (filesystem == NULL) {
        LOG(WARN, "Disk module failed to create %s", name);
        return;
    }
    disk_module.fss[index] = filesystem;
}

static open_file *disk_module_find_open_file(const file_handle handle) {
    if (handle == FILE_HANDLE_INVALID) {
        return NULL;
    }
    return open_files_get_ptr(&disk_module.files, &handle);
}


uint64_t disk_module_open_files_count() {
    return open_files_count(&disk_module.files);
}
uint64_t disk_module_files_lifetime_count() {
    return disk_module.files_counter;
}
