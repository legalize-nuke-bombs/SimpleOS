#include "task_files.h"
#include "api.h"
#include "modules/user/disk_module/disk_module.h"
#include <shared/limits.h>


void task_files_create(task_files *this) {
    task_file_entries_create(&this->entries);
    share_offers_create(&this->outgoing_offers);
    this->next_offer_id = 1;
}
void task_files_destroy(task_files *this) {
    share_offers_destroy_all(&this->outgoing_offers);
    for (uint64_t i = 0; i < task_file_entries_count(&this->entries); i++) {
        const file_handle handle = *task_file_entries_get(&this->entries, i);
        if (handle != FILE_HANDLE_INVALID) {
            disk_module_file_close(handle);
        }
    }
    task_file_entries_destroy(&this->entries);
}


file_handle task_files_get_handle(const task_files *this, const uint64_t fd) {
    if (fd == FD_INVALID) {
        return FILE_HANDLE_INVALID;
    }
    const file_handle *handle = task_file_entries_get(&this->entries, fd);
    return handle == NULL ? FILE_HANDLE_INVALID : *handle;
}
bool task_files_install(task_files *this, const uint64_t fd, const file_handle handle) {
    if (fd == FD_INVALID || handle == FILE_HANDLE_INVALID || task_files_get_handle(this, fd) != FILE_HANDLE_INVALID) {
        return false;
    }
    if (fd >= task_file_entries_count(&this->entries) && !task_file_entries_resize(&this->entries, fd + 1)) {
        return false;
    }
    if (!disk_module_file_retain(handle)) {
        return false;
    }
    task_file_entries_set(&this->entries, fd, handle);
    return true;
}
uint64_t task_files_install_first_free(task_files *this, const file_handle handle) {
    if (handle == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    if (task_file_entries_count(&this->entries) < FD_FIRST_FREE && !task_file_entries_resize(&this->entries, FD_FIRST_FREE)) {
        return FD_INVALID;
    }

    uint64_t fd = FD_FIRST_FREE;
    while (fd < task_file_entries_count(&this->entries) && *task_file_entries_get(&this->entries, fd) != FILE_HANDLE_INVALID) {
        fd++;
    }
    if (fd == UINT64_MAX) {
        return FD_INVALID;
    }

    const bool appended = fd == task_file_entries_count(&this->entries);
    if (appended && !task_file_entries_add(&this->entries, FILE_HANDLE_INVALID)) {
        return FD_INVALID;
    }
    if (!disk_module_file_retain(handle)) {
        if (appended) {
            task_file_entries_pop_back(&this->entries);
        }
        return FD_INVALID;
    }
    task_file_entries_set(&this->entries, fd, handle);
    return fd;
}

uint64_t task_files_open(task_files *this, const char *path, const file_mode mode) {
    if (path == NULL) {
        return FD_INVALID;
    }
    const file_handle handle = disk_module_file_open(path, mode);
    if (handle == FILE_HANDLE_INVALID) {
        return FD_INVALID;
    }
    const uint64_t fd = task_files_install_first_free(this, handle);
    disk_module_file_close(handle);
    return fd;
}
bool task_files_close(task_files *this, const uint64_t fd) {
    const file_handle handle = task_files_get_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID || !disk_module_file_close(handle)) {
        return false;
    }
    task_file_entries_set(&this->entries, fd, FILE_HANDLE_INVALID);
    return true;
}
int64_t task_files_read(task_files *this, const uint64_t fd, const uint64_t size, void *buffer) {
    const file_handle handle = task_files_get_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID || size > INT64_MAX || (buffer == NULL && size != 0)) {
        return -1;
    }
    return (int64_t)disk_module_file_read(handle, size, buffer);
}
int64_t task_files_write(task_files *this, const uint64_t fd, const uint64_t size, const void *buffer) {
    if (size > INT64_MAX || (buffer == NULL && size != 0)) {
        return -1;
    }
    const file_handle handle = task_files_get_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID) {
        return fd == FD_STDOUT || fd == FD_STDERR ? (int64_t)size : -1;
    }
    return (int64_t)disk_module_file_write(handle, size, buffer);
}
int64_t task_files_seek(task_files *this, const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const file_handle handle = task_files_get_handle(this, fd);
    if (handle == FILE_HANDLE_INVALID) {
        return -1;
    }
    return (int64_t)disk_module_file_seek(handle, offset, origin);
}
uint64_t task_files_size(const task_files *this, const uint64_t fd) {
    const file_handle handle = task_files_get_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? 0 : disk_module_file_size(handle);
}
const void* task_files_direct_read(const task_files *this, const uint64_t fd) {
    const file_handle handle = task_files_get_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? NULL : disk_module_file_direct_read(handle);
}
void* task_files_direct_write(const task_files *this, const uint64_t fd) {
    const file_handle handle = task_files_get_handle(this, fd);
    return handle == FILE_HANDLE_INVALID ? NULL : disk_module_file_direct_write(handle);
}


bool task_files_create_offer(task_files *this, const uint64_t source_pid, const uint64_t target_pid, const uint64_t count, const uint64_t *source_fds, event_reliable_files_shared *event) {
    if (source_pid == 0 || target_pid == 0 || source_fds == NULL || event == NULL || count == 0 || count > FILE_SHARE_MAX_FILES || this->next_offer_id == 0) {
        return false;
    }

    *event = (event_reliable_files_shared){
        .source_pid = source_pid,
        .offer_id = this->next_offer_id,
        .count = count,
    };
    share_offer offer = {
        .id = this->next_offer_id,
        .target_pid = target_pid,
    };
    for (uint64_t i = 0; i < count; i++) {
        const file_handle handle = task_files_get_handle(this, source_fds[i]);
        if (handle == FILE_HANDLE_INVALID || !disk_module_file_retain(handle)) {
            share_offer_destroy(&offer);
            return false;
        }
        offer.handles[offer.count] = handle;
        offer.count++;
        event->source_fds[i] = source_fds[i];
    }
    if (!share_offers_add(&this->outgoing_offers, offer)) {
        share_offer_destroy(&offer);
        return false;
    }

    this->next_offer_id = this->next_offer_id == UINT64_MAX ? 0 : this->next_offer_id + 1;
    return true;
}
share_offer* task_files_get_offer(task_files *this, const uint64_t offer_id) {
    return share_offers_find(&this->outgoing_offers, offer_id);
}
bool task_files_remove_offer(task_files *this, const uint64_t offer_id) {
    return share_offers_remove(&this->outgoing_offers, offer_id);
}
