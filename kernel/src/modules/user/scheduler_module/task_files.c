#include "task_files.h"
#include <kernel/file_descriptor.h>
#include "modules/user/disk_module/disk_module.h"
#include <shared/limits.h>


void task_files_create(task_files *this) {
    task_file_list_create(&this->files);
}
void task_files_destroy(task_files *this) {
    for (uint64_t i = 0; i < task_file_list_count(&this->files); i++) {
        const file_handle file = *task_file_list_get(&this->files, i);
        if (file != FILE_HANDLE_INVALID) {
            disk_module_file_close(file);
        }
    }
    task_file_list_destroy(&this->files);
}


file_handle task_files_get_file(const task_files *this, const uint64_t fd) {
    if (fd == FD_INVALID) {
        return FILE_HANDLE_INVALID;
    }
    const file_handle *file = task_file_list_get(&this->files, fd);
    return file == NULL ? FILE_HANDLE_INVALID : *file;
}
bool task_files_install(task_files *this, const uint64_t fd, const file_handle file) {
    if (fd == FD_INVALID || file == FILE_HANDLE_INVALID || task_files_get_file(this, fd) != FILE_HANDLE_INVALID) {
        return false;
    }
    if (fd >= task_file_list_count(&this->files) && !task_file_list_resize(&this->files, fd + 1)) {
        return false;
    }
    if (!disk_module_file_retain(file)) {
        return false;
    }
    task_file_list_set(&this->files, fd, file);
    return true;
}
uint64_t task_files_install_first_free(task_files *this, const file_handle file) {
    if (file == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    if (task_file_list_count(&this->files) < FD_FIRST_FREE && !task_file_list_resize(&this->files, FD_FIRST_FREE)) {
        return FD_INVALID;
    }

    uint64_t fd = FD_FIRST_FREE;
    while (fd < task_file_list_count(&this->files) && *task_file_list_get(&this->files, fd) != FILE_HANDLE_INVALID) {
        fd++;
    }
    if (fd == UINT64_MAX) {
        return FD_INVALID;
    }

    const bool appended = fd == task_file_list_count(&this->files);
    if (appended && !task_file_list_add(&this->files, FILE_HANDLE_INVALID)) {
        return FD_INVALID;
    }
    if (!disk_module_file_retain(file)) {
        if (appended) {
            task_file_list_pop_back(&this->files);
        }
        return FD_INVALID;
    }
    task_file_list_set(&this->files, fd, file);
    return fd;
}
uint64_t task_files_open(task_files *this, const char *path, const file_mode mode) {
    if (path == NULL) {
        return FD_INVALID;
    }
    const file_handle file = disk_module_file_open(path, mode);
    if (file == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    const uint64_t fd = task_files_install_first_free(this, file);
    disk_module_file_close(file);
    return fd;
}
bool task_files_close(task_files *this, const uint64_t fd) {
    const file_handle file = task_files_get_file(this, fd);
    if (file == FILE_HANDLE_INVALID || !disk_module_file_close(file)) {
        return false;
    }
    task_file_list_set(&this->files, fd, FILE_HANDLE_INVALID);
    return true;
}
int64_t task_files_read(task_files *this, const uint64_t fd, const uint64_t size, void *buffer) {
    const file_handle file = task_files_get_file(this, fd);
    if (file == FILE_HANDLE_INVALID || size > INT64_MAX || (buffer == NULL && size)) {
        return -1;
    }
    return disk_module_file_read(file, size, buffer);
}
int64_t task_files_write(task_files *this, const uint64_t fd, const uint64_t size, const void *buffer) {
    if (size > INT64_MAX || (buffer == NULL && size)) {
        return -1;
    }
    const file_handle file = task_files_get_file(this, fd);
    if (file == FILE_HANDLE_INVALID) {
        return -1;
    }
    return (int64_t)disk_module_file_write(file, size, buffer);
}
int64_t task_files_seek(task_files *this, const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const file_handle file = task_files_get_file(this, fd);
    if (file == FILE_HANDLE_INVALID) {
        return -1;
    }
    return disk_module_file_seek(file, offset, origin);
}
uint64_t task_files_size(const task_files *this, const uint64_t fd) {
    const file_handle file = task_files_get_file(this, fd);
    return file == FILE_HANDLE_INVALID ? 0 : disk_module_file_size(file);
}
