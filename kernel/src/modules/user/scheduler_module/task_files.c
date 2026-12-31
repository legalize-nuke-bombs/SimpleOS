#include "task_files.h"
#include <kernel/fs/file_descriptor.h>
#include <kernel/fs/file_error.h>
#include "modules/user/disk_module/disk_module.h"
#include <shared/limits.h>


void task_files_create(task_files *this) {
    task_file_list_create(&this->files);
}
void task_files_destroy(task_files *this) {
    for (uint64_t i = 0; i < task_file_list_count(&this->files); i++) {
        file *file = *task_file_list_get(&this->files, i);
        if (file) {
            file_close(file);
        }
    }
    task_file_list_destroy(&this->files);
}


file* task_files_get_file(const task_files *this, const uint64_t fd) {
    if (fd == FD_INVALID) {
        return NULL;
    }
    file *const *file = task_file_list_get(&this->files, fd);
    return file == NULL ? NULL : *file;
}
bool task_files_install(task_files *this, const uint64_t fd, file *file) {
    if (fd == FD_INVALID || file == NULL || task_files_get_file(this, fd) != NULL) {
        return false;
    }
    if (fd >= task_file_list_count(&this->files) && !task_file_list_resize(&this->files, fd + 1)) {
        return false;
    }
    task_file_list_set(&this->files, fd, file);
    return true;
}
uint64_t task_files_install_first_free(task_files *this, file *file) {
    if (file == NULL) {
        return FD_INVALID;
    }

    uint64_t fd = FD_FIRST_FREE;
    while (fd < task_file_list_count(&this->files) && *task_file_list_get(&this->files, fd) != NULL) {
        fd++;
    }
    if (fd == FD_INVALID) {
        return FD_INVALID;
    }
    if (fd >= task_file_list_count(&this->files) && !task_file_list_resize(&this->files, fd + 1)) {
        return FD_INVALID;
    }
    task_file_list_set(&this->files, fd, file);
    return fd;
}
int64_t task_files_open(task_files *this, const char *path, const file_mode mode) {
    if (path == NULL) {
        return file_error_invalid_argument;
    }
    file_error error;
    file *file = disk_module_file_open(path, mode, &error);
    if (file == NULL) {
        return error;
    }

    const uint64_t fd = task_files_install_first_free(this, file);
    if (fd == FD_INVALID) {
        file_close(file);
        return file_error_memory;
    }
    return (int64_t)fd;
}
file_error task_files_clone_stdio(task_files *this, const task_files *source, const uint64_t stdio[3]) {
    if (stdio == NULL) {
        return file_error_ok;
    }
    for (uint64_t i = 0; i < 3; i++) {
        const uint64_t source_fd = stdio[i];
        if (source_fd == FD_INVALID) {
            continue;
        }
        file *source_file = task_files_get_file(source, source_fd);
        if (source_file == NULL) {
            return file_error_bad_descriptor;
        }
        if (source_file->vtable->clone == NULL) {
            return file_error_unsupported;
        }

        file *cloned = file_clone(source_file);
        if (cloned == NULL) {
            return file_error_memory;
        }
        if (!task_files_install(this, i, cloned)) {
            file_close(cloned);
            return file_error_memory;
        }
    }
    return file_error_ok;
}
bool task_files_install_group(task_files *this, const uint64_t count, file *const *files, uint64_t *fds) {
    if (this == NULL || files == NULL || fds == NULL || count == 0 || count > UINT64_MAX - task_file_list_count(&this->files)) {
        return false;
    }
    for (uint64_t i = 0; i < count; i++) {
        if (files[i] == NULL) {
            return false;
        }
    }
    if (!task_file_list_reserve(&this->files, task_file_list_count(&this->files) + count)) {
        return false;
    }

    for (uint64_t i = 0; i < count; i++) {
        uint64_t fd = FD_FIRST_FREE;
        while (fd < task_file_list_count(&this->files) && *task_file_list_get(&this->files, fd) != NULL) {
            fd++;
        }
        if (fd == FD_INVALID || (fd >= task_file_list_count(&this->files) && !task_file_list_resize(&this->files, fd + 1))) {
            for (uint64_t j = 0; j < i; j++) {
                task_file_list_set(&this->files, fds[j], NULL);
            }
            return false;
        }
        task_file_list_set(&this->files, fd, files[i]);
        fds[i] = fd;
    }
    return true;
}
bool task_files_close(task_files *this, const uint64_t fd) {
    file *file = task_files_get_file(this, fd);
    if (file == NULL || !file_close(file)) {
        return false;
    }
    task_file_list_set(&this->files, fd, NULL);
    return true;
}
int64_t task_files_read(task_files *this, const uint64_t fd, const uint64_t size, void *buffer) {
    file *file = task_files_get_file(this, fd);
    if (file == NULL) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == NULL && size)) {
        return file_error_invalid_argument;
    }
    return file_read(file, size, buffer);
}
int64_t task_files_write(task_files *this, const uint64_t fd, const uint64_t size, const void *buffer) {
    file *file = task_files_get_file(this, fd);
    if (file == NULL) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == NULL && size)) {
        return file_error_invalid_argument;
    }
    return file_write(file, size, buffer);
}
int64_t task_files_seek(task_files *this, const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    file *file = task_files_get_file(this, fd);
    return file == NULL ? file_error_bad_descriptor : file_seek(file, offset, origin);
}
int64_t task_files_size(const task_files *this, const uint64_t fd) {
    file *file = task_files_get_file(this, fd);
    return file == NULL ? file_error_bad_descriptor : file_size(file);
}
