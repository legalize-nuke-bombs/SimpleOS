#include "task_resources.h"
#include "api.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <shared/limits.h>



void task_resources_create(struct task_resources *this) {
    task_files_create(&this->files);
    task_allocations_create(&this->allocations);
}
void task_resources_destroy(struct task_resources *this) {
    for (uint64_t i = 0; i < task_files_count(&this->files); i++) {
        const file_handle handle = *task_files_get(&this->files, i);
        if (handle != FILE_HANDLE_INVALID) {
            disk_module_file_close(handle);
        }
    }
    task_files_destroy(&this->files);

    for (int64_t i = (int64_t)task_allocations_count(&this->allocations) - 1; i >= 0; i--) {
        memory_module_free_pages(*task_allocations_get(&this->allocations, (uint64_t)i));
    }
    task_allocations_destroy(&this->allocations);
}


file_handle task_resources_get_file_handle(const struct task_resources *this, const uint64_t fd) {
    if (fd == FD_INVALID) {
        return FILE_HANDLE_INVALID;
    }
    const file_handle *handle = task_files_get(&this->files, fd);
    return handle == NULL ? FILE_HANDLE_INVALID : *handle;
}

bool task_resources_file_install(struct task_resources *this, const uint64_t fd, const file_handle handle) {
    if (fd == FD_INVALID || handle == FILE_HANDLE_INVALID || task_resources_get_file_handle(this, fd) != FILE_HANDLE_INVALID) {
        return false;
    }
    if (fd >= task_files_count(&this->files) && !task_files_resize(&this->files, fd + 1)) {
        return false;
    }
    if (!disk_module_file_retain(handle)) {
        return false;
    }
    task_files_set(&this->files, fd, handle);
    return true;
}

uint64_t task_resources_file_install_first_free(struct task_resources *this, const file_handle handle) {
    if (handle == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    if (task_files_count(&this->files) < FD_FIRST_FREE && !task_files_resize(&this->files, FD_FIRST_FREE)) {
        return FD_INVALID;
    }

    uint64_t fd = FD_FIRST_FREE;
    while (fd < task_files_count(&this->files) && *task_files_get(&this->files, fd) != FILE_HANDLE_INVALID) {
        fd++;
    }
    if (fd == UINT64_MAX) {
        return FD_INVALID;
    }

    const bool appended = fd == task_files_count(&this->files);
    if (appended && !task_files_add(&this->files, FILE_HANDLE_INVALID)) {
        return FD_INVALID;
    }
    if (!disk_module_file_retain(handle)) {
        if (appended) {
            task_files_pop_back(&this->files);
        }
        return FD_INVALID;
    }
    task_files_set(&this->files, fd, handle);
    return fd;
}

uint64_t task_resources_file_open(struct task_resources *this, const char *path, const file_mode mode) {
    if (path == NULL) {
        return FD_INVALID;
    }
    const file_handle handle = disk_module_file_open(path, mode);
    if (handle == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    const uint64_t fd = task_resources_file_install_first_free(this, handle);
    disk_module_file_close(handle);
    return fd;
}
bool task_resources_file_close(struct task_resources *this, const uint64_t fd) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID || !disk_module_file_close(handle)) {
        return false;
    }
    task_files_set(&this->files, fd, FILE_HANDLE_INVALID);
    return true;
}
int64_t task_resources_file_read(const struct task_resources *this, const uint64_t fd, const uint64_t size, void *buffer) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID || size > INT64_MAX || (buffer == NULL && size != 0)) {
        return -1;
    }
    return (int64_t)disk_module_file_read(handle, size, buffer);
}
int64_t task_resources_file_write(struct task_resources *this, const uint64_t fd, const uint64_t size, const void *buffer) {
    if (size > INT64_MAX || (buffer == NULL && size != 0)) {
        return -1;
    }
    const file_handle handle = task_resources_get_file_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID) {
        return fd == FD_STDOUT || fd == FD_STDERR ? (int64_t)size : -1;
    }
    return disk_module_file_write(handle, size, buffer);
}
int64_t task_resources_file_seek(const struct task_resources *this, const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID) {
        return -1;
    }
    return disk_module_file_seek(handle, offset, origin);
}
uint64_t task_resources_file_size(const struct task_resources *this, const uint64_t fd) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? 0 : disk_module_file_size(handle);
}
const void* task_resources_file_direct_read(const struct task_resources *this, const uint64_t fd) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? NULL : disk_module_file_direct_read(handle);
}
void* task_resources_file_direct_write(const struct task_resources *this, const uint64_t fd) {
    const file_handle handle = task_resources_get_file_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? NULL : disk_module_file_direct_write(handle);
}


void* task_resources_allocate_pages(struct task_resources *this, const uint64_t pages_num) {
    // User allocations are always zeroed before becoming visible to the task.
    void *ptr = memory_module_allocate_pages(pages_num, true);
    if (ptr == NULL) {
        return NULL;
    }
    if (!task_allocations_add(&this->allocations, ptr)) {
        memory_module_free_pages(ptr);
        return NULL;
    }
    return ptr;
}
bool task_resources_free_pages(struct task_resources *this, void *ptr) {
    for (uint64_t i = 0; i < task_allocations_count(&this->allocations); i++) {
        if (*task_allocations_get(&this->allocations, i) != ptr) {
            continue;
        }
        if (!memory_module_free_pages(ptr)) {
            return false;
        }

        const uint64_t last = task_allocations_count(&this->allocations) - 1;
        if (i != last) {
            task_allocations_set(&this->allocations, i, *task_allocations_get(&this->allocations, last));
        }
        task_allocations_pop_back(&this->allocations);
        return true;
    }
    return false;
}
