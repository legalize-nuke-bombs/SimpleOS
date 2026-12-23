#include "task_resources.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <shared/limits.h>

#define TASK_FIRST_FD 1


void task_resources_create(struct task_resources *this) {
    task_files_create(&this->files);
    task_allocations_create(&this->allocations);
    task_tabs_create(&this->tabs);
}
void task_resources_destroy(struct task_resources *this) {
    for (uint64_t i = 0; i < this->files.count; i++) {
        file *handle = *task_files_get(&this->files, i);
        if (handle != NULL) {
            disk_module_file_close(handle);
        }
    }
    task_files_destroy(&this->files);

    for (int64_t i = (int64_t)this->allocations.count - 1; i >= 0; i--) {
        memory_module_free_pages(*task_allocations_get(&this->allocations, (uint64_t)i));
    }
    task_allocations_destroy(&this->allocations);
    task_tabs_destroy(&this->tabs);
}


static file* task_resources_get_file(const struct task_resources *this, const uint64_t fd) {
    if (fd == 0) {
        return NULL;
    }
    file **handle = task_files_get(&this->files, fd);
    return handle == NULL ? NULL : *handle;
}

uint64_t task_resources_file_open(struct task_resources *this, const char *path) {
    if (path == NULL) {
        return 0;
    }
    if (this->files.count < TASK_FIRST_FD && !task_files_resize(&this->files, TASK_FIRST_FD)) {
        return 0;
    }

    uint64_t fd = TASK_FIRST_FD;
    while (fd < this->files.count && *task_files_get(&this->files, fd) != NULL) {
        fd++;
    }

    const bool appended = fd == this->files.count;
    if (appended && !task_files_add(&this->files, NULL)) {
        return 0;
    }

    file *handle = disk_module_file_open(path, file_mode_read);
    if (handle == NULL) {
        if (appended) {
            task_files_pop_back(&this->files);
        }
        return 0;
    }
    task_files_set(&this->files, fd, handle);
    return fd;
}
bool task_resources_file_close(struct task_resources *this, const uint64_t fd) {
    file *handle = task_resources_get_file(this, fd);
    if (handle == NULL || !disk_module_file_close(handle)) {
        return false;
    }
    task_files_set(&this->files, fd, NULL);
    return true;
}
int64_t task_resources_file_read(const struct task_resources *this, const uint64_t fd, const uint64_t size, void *buffer) {
    file *handle = task_resources_get_file(this, fd);
    if (handle == NULL || size > INT64_MAX || (buffer == NULL && size != 0)) {
        return -1;
    }
    return (int64_t)disk_module_file_read(handle, size, buffer);
}
int64_t task_resources_file_seek(const struct task_resources *this, const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    file *handle = task_resources_get_file(this, fd);
    if (handle == NULL) {
        return -1;
    }
    return disk_module_file_seek(handle, offset, origin);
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
    for (uint64_t i = 0; i < this->allocations.count; i++) {
        if (*task_allocations_get(&this->allocations, i) != ptr) {
            continue;
        }
        if (!memory_module_free_pages(ptr)) {
            return false;
        }

        const uint64_t last = this->allocations.count - 1;
        if (i != last) {
            task_allocations_set(&this->allocations, i, *task_allocations_get(&this->allocations, last));
        }
        task_allocations_pop_back(&this->allocations);
        return true;
    }
    return false;
}


bool task_resources_book_tab(struct task_resources *this, const uint64_t tab) {
    return task_resources_has_tab(this, tab) || task_tabs_add(&this->tabs, tab);
}
bool task_resources_release_tab(struct task_resources *this, const uint64_t tab) {
    for (uint64_t i = 0; i < this->tabs.count; i++) {
        if (*task_tabs_get(&this->tabs, i) != tab) {
            continue;
        }

        const uint64_t last = this->tabs.count - 1;
        if (i != last) {
            task_tabs_set(&this->tabs, i, *task_tabs_get(&this->tabs, last));
        }
        task_tabs_pop_back(&this->tabs);
        return true;
    }
    return false;
}
bool task_resources_has_tab(const struct task_resources *this, const uint64_t tab) {
    for (uint64_t i = 0; i < this->tabs.count; i++) {
        if (*task_tabs_get(&this->tabs, i) == tab) {
            return true;
        }
    }
    return false;
}
