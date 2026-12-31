#include "scheduler_api_module.h"
#include "core/name.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_module/task.h"
#include "modules/user/scheduler_module/service_registry.h"
#include "modules/user/scheduler_module/tab_registry.h"
#include "modules/core/display_module/display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "modules/user/random_module/random_module.h"
#include <shared/cpu.h>
#include <kernel/fs/file_error.h>
#include <kernel/fs/file_descriptor.h>
#include "file/file.h"
#include "core/engine.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/core/interruption_handler_module/interruption_code.h"
#include "modules/core/interruption_handler_module/interruption_handler_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "pipefs/pipefs.h"
#include "shmfs/shmfs.h"
#include "modules/user/scheduler_module/file_offers.h"


static void scheduler_api_module_on_create();
static void scheduler_api_module_on_destroy();
const struct user_module_vtable scheduler_api_module_vtable = {
    .base.name = "scheduler_api",
    .base.on_create = scheduler_api_module_on_create,
    .base.on_destroy = scheduler_api_module_on_destroy,
    MODULE_DEPS(&scheduler_module, &random_module, &memory_module, &disk_module)
};
struct scheduler_api_module {
    struct user_module base;
} scheduler_api_module;


extern const api scheduler_api;


static void scheduler_api_module_on_create() {
    scheduler_module_set_api(&scheduler_api);
}
static void scheduler_api_module_on_destroy() {
    scheduler_module_set_api(nullptr);
}


static SIMPLEOS_KAPI_ABI void scheduler_api_module_os_name(const char **name, const char **version) {
    if (name) {
        *name = NAME;
    }
    if (version) {
        *version = VERSION_STR;
    }
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_reset(const uint32_t reset_type) {
    return engine_mark_stop(reset_type);
}

static SIMPLEOS_KAPI_ABI __attribute__((noreturn)) void scheduler_api_module_exit(const int64_t code) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    if (task != nullptr) {
        task->exit_code = code;
        task->state = task_state_finished;
    }
    cpu_interrupts_restore(interrupt_flags);
    while (true) {
        cpu_hlt();
    }
}
static SIMPLEOS_KAPI_ABI task_execute_result scheduler_api_module_execute(const char *name, const void *image, const uint64_t image_size, const bool block_untrusted, const uint64_t *stdio, const uint64_t user_args_num, const char **user_args) {
    const uint64_t parent_pid = scheduler_module_current_pid();
    if (parent_pid == 0 || image == nullptr || image_size == 0) {
        return (task_execute_result){.ok = false, .error = task_execute_error_invalid_argument};
    }
    return scheduler_module_register_task(parent_pid, name, image, image_size, block_untrusted, stdio, user_args_num, user_args);
}
static SIMPLEOS_KAPI_ABI child_exit_result scheduler_api_module_take_any_child_exit(child_exit *exit) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const child_exit_result result = scheduler_module_take_any_child_exit(exit);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI child_exit_result scheduler_api_module_take_specific_child_exit(const uint64_t pid, child_exit *exit) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const child_exit_result result = scheduler_module_take_specific_child_exit(pid, exit);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI void scheduler_api_module_tasks_count(uint64_t *active_count, uint64_t *lifetime_count) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    scheduler_module_tasks_count(active_count, lifetime_count);
    cpu_interrupts_restore(interrupt_flags);
}
static SIMPLEOS_KAPI_ABI void scheduler_api_module_files_count(uint64_t *opened_count, uint64_t *lifetime_count) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    file_get_counts(opened_count, lifetime_count);
    cpu_interrupts_restore(interrupt_flags);
}
static SIMPLEOS_KAPI_ABI uint64_t scheduler_api_module_tasks_list(task_representation *representations, const uint64_t len) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t result = scheduler_module_tasks_list(representations, len);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_service_reserve(const char *name) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && service_registry_reserve(task->pid, name);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_service_release() {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && service_registry_release(task->pid);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI uint64_t scheduler_api_module_service_find(const char *name) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const uint64_t result = task == nullptr ? 0 : service_registry_find(name);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static SIMPLEOS_KAPI_ABI bool scheduler_api_module_display_book_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && tab != DISPLAY_MODULE_KERNEL_TAB && tab_registry_book(task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_display_release_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && tab_registry_release(task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI void scheduler_api_module_display_get_current_tab(bool *visible, uint64_t *tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t current_tab = display_module_get_tab();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool current_tab_visible = task != nullptr && tab_registry_owns(task->pid, current_tab);
    if (visible) {
        *visible = current_tab_visible;
    }
    if (tab) {
        *tab = current_tab;
    }
    cpu_interrupts_restore(interrupt_flags);
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_console_write(const uint64_t tab, const uint64_t size, const char *data, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && (data != nullptr || size == 0) && tab_registry_owns(task->pid, tab);
    if (result) {
        display_module_write((uint16_t)tab, color, data, size);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_console_flush(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && tab_registry_owns(task->pid, tab);
    if (result) {
        display_module_flush((uint16_t)tab);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_console_set_bg_color(const uint64_t tab, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && tab_registry_owns(task->pid, tab);
    if (result) {
        display_module_set_bg_color((uint16_t)tab, color);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI uint32_t scheduler_api_module_graphics_width() {
    return graphics_module_fb_width();
}
static SIMPLEOS_KAPI_ABI uint32_t scheduler_api_module_graphics_height() {
    return graphics_module_fb_height();
}
static SIMPLEOS_KAPI_ABI uint32_t scheduler_api_module_graphics_pitch() {
    return graphics_module_fb_pitch();
}
static SIMPLEOS_KAPI_ABI uint64_t scheduler_api_module_graphics_size() {
    return graphics_module_fb_size();
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_graphics_put_pixels(const uint64_t tab, const uint32_t *pixels, const uint64_t size_bytes) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    bool result = task != nullptr && pixels != nullptr && size_bytes == graphics_module_fb_size() && tab_registry_owns(task->pid, tab);
    if (result) {
        result = display_module_put_pixels((uint16_t)tab, pixels);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_input_read(input_event *event) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && input_queue_read(&task->input, event);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_file_open(const char *path, const file_mode mode) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const int64_t result = task == nullptr ? file_error_bad_descriptor : task_files_open(&task->files, path, mode);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_file_close(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && task_files_close(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_file_read(const uint64_t fd, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const int64_t result = task == nullptr ? file_error_bad_descriptor : task_files_read(&task->files, fd, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_file_write(const uint64_t fd, const uint64_t size, const void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const int64_t result = task == nullptr ? file_error_bad_descriptor : task_files_write(&task->files, fd, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_file_seek(const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const int64_t result = task == nullptr ? file_error_bad_descriptor : task_files_seek(&task->files, fd, offset, origin);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_file_size(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const int64_t result = task == nullptr ? file_error_bad_descriptor : task_files_size(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static int64_t scheduler_api_module_install_file(struct task *task, file *file) {
    const uint64_t fd = task_files_install_first_free(&task->files, file);
    if (fd == FD_INVALID) {
        file_close(file);
        return file_error_memory;
    }
    return (int64_t)fd;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_pipe_create(const uint64_t capacity, const uint64_t record_size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    if (task == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return file_error_bad_descriptor;
    }

    file_error error;
    file *file = pipefs_create(capacity, record_size, &error);
    if (file == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return error;
    }
    const int64_t fd = scheduler_api_module_install_file(task, file);
    cpu_interrupts_restore(interrupt_flags);
    return fd;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_pipe_open(const uint64_t fd, const file_access access) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    if (task == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return file_error_bad_descriptor;
    }

    file_error error;
    file *file = pipefs_open(task_files_get_file(&task->files, fd), access, &error);
    if (file == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return error;
    }
    const int64_t opened_fd = scheduler_api_module_install_file(task, file);
    cpu_interrupts_restore(interrupt_flags);
    return opened_fd;
}

static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_shm_create(const uint64_t size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    if (task == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return file_error_bad_descriptor;
    }

    file_error error;
    file *file = shmfs_create(size, &error);
    if (file == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return error;
    }
    const int64_t fd = scheduler_api_module_install_file(task, file);
    cpu_interrupts_restore(interrupt_flags);
    return fd;
}
static SIMPLEOS_KAPI_ABI int64_t scheduler_api_module_shm_open(const uint64_t fd, const file_access access) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    if (task == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return file_error_bad_descriptor;
    }

    file_error error;
    file *file = shmfs_open(task_files_get_file(&task->files, fd), access, &error);
    if (file == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return error;
    }
    const int64_t opened_fd = scheduler_api_module_install_file(task, file);
    cpu_interrupts_restore(interrupt_flags);
    return opened_fd;
}
static SIMPLEOS_KAPI_ABI const void* scheduler_api_module_file_direct_read(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const void *result = task == nullptr ? nullptr : file_direct_read(task_files_get_file(&task->files, fd));
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI void* scheduler_api_module_file_direct_write(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    void *result = task == nullptr ? nullptr : file_direct_write(task_files_get_file(&task->files, fd));
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_file_share(const uint64_t target_pid, const uint64_t count, const uint64_t *fds) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *source = scheduler_module_get_task(scheduler_module_current_pid());
    const struct task *target = scheduler_module_get_task(target_pid);
    const bool result = source != nullptr && target != nullptr && target->state != task_state_finished && file_offers_add(source->pid, target_pid, &source->files, count, fds);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI file_share_result scheduler_api_module_file_share_next(file_offer_inbox_entry *entry) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const file_share_result result = task == nullptr ? file_share_invalid_argument : file_offers_next(task->pid, entry);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_file_share_accept(const uint64_t source_pid, const uint64_t offer_id, const uint64_t count, uint64_t *fds) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && file_offers_accept(task->pid, source_pid, offer_id, count, &task->files, fds);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_file_share_reject(const uint64_t source_pid, const uint64_t offer_id) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && file_offers_reject(task->pid, source_pid, offer_id);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static SIMPLEOS_KAPI_ABI void* scheduler_api_module_memory_allocate_pages(const uint64_t pages_num) {
    const uint64_t pid = scheduler_module_current_pid();
    void *result = memory_module_allocate_pages(pages_num, true);
    if (result == nullptr) {
        return nullptr;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(pid);
    const bool registered = task != nullptr && task_memory_register_allocation(&task->memory, result);
    cpu_interrupts_restore(interrupt_flags);
    if (!registered) {
        memory_module_free_pages(result);
        return nullptr;
    }
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_memory_free_pages(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && task_memory_free_pages(&task->memory, ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_memory_free_pages_range(void *ptr, const uint64_t size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const bool result = task != nullptr && task_memory_free_pages_range(&task->memory, ptr, size);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI uint64_t scheduler_api_module_memory_get_allocation_size(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *const task = scheduler_module_get_task(scheduler_module_current_pid());
    const uint64_t result = task == nullptr ? 0 : task_memory_get_allocation_size(&task->memory, ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI void scheduler_api_module_memory_get_stats(uint64_t *used, uint64_t *total_available, uint64_t *total_all) {
    memory_module_get_stats(used, total_available, total_all);
}



static SIMPLEOS_KAPI_ABI bool scheduler_api_module_interruptions_count(uint64_t *calls_count_arr, const uint64_t capacity) {
    if (calls_count_arr == nullptr || capacity < INTERRUPTION_CODES_NUM) {
        return false;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    for (uint64_t i = 0; i < INTERRUPTION_CODES_NUM; i++) {
        calls_count_arr[i] = interruption_handler_module_calls_count(i);
    }
    cpu_interrupts_restore(interrupt_flags);
    return true;
}


static SIMPLEOS_KAPI_ABI bool scheduler_api_module_random_next(const uint64_t size, void *output) {
    return random_module_next(output, size);
}


static SIMPLEOS_KAPI_ABI bool scheduler_api_module_clock_get_time(clock_time *time) {
    if (time == nullptr) {
        return false;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = clock_dumb_get_time(time);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static SIMPLEOS_KAPI_ABI bool scheduler_api_module_clock_get_ns(uint64_t *ns) {
    if (ns == nullptr) {
        return false;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = clock_dumb_get_ns(ns);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
const api scheduler_api = {
    .os_name = scheduler_api_module_os_name,
    .reset = scheduler_api_module_reset,
    .exit = scheduler_api_module_exit,
    .execute = scheduler_api_module_execute,
    .take_any_child_exit = scheduler_api_module_take_any_child_exit,
    .take_specific_child_exit = scheduler_api_module_take_specific_child_exit,
    .tasks_count = scheduler_api_module_tasks_count,
    .files_count = scheduler_api_module_files_count,
    .tasks_list = scheduler_api_module_tasks_list,
    .service_reserve = scheduler_api_module_service_reserve,
    .service_release = scheduler_api_module_service_release,
    .service_find = scheduler_api_module_service_find,
    .display_book_tab = scheduler_api_module_display_book_tab,
    .display_release_tab = scheduler_api_module_display_release_tab,
    .display_get_current_tab = scheduler_api_module_display_get_current_tab,
    .console_write = scheduler_api_module_console_write,
    .console_flush = scheduler_api_module_console_flush,
    .console_set_bg_color = scheduler_api_module_console_set_bg_color,
    .graphics_width = scheduler_api_module_graphics_width,
    .graphics_height = scheduler_api_module_graphics_height,
    .graphics_pitch = scheduler_api_module_graphics_pitch,
    .graphics_size = scheduler_api_module_graphics_size,
    .graphics_put_pixels = scheduler_api_module_graphics_put_pixels,
    .input_read = scheduler_api_module_input_read,
    .file_open = scheduler_api_module_file_open,
    .file_close = scheduler_api_module_file_close,
    .file_read = scheduler_api_module_file_read,
    .file_write = scheduler_api_module_file_write,
    .file_seek = scheduler_api_module_file_seek,
    .file_size = scheduler_api_module_file_size,
    .pipe_create = scheduler_api_module_pipe_create,
    .pipe_open = scheduler_api_module_pipe_open,
    .shm_create = scheduler_api_module_shm_create,
    .shm_open = scheduler_api_module_shm_open,
    .file_direct_read = scheduler_api_module_file_direct_read,
    .file_direct_write = scheduler_api_module_file_direct_write,
    .file_share = scheduler_api_module_file_share,
    .file_share_next = scheduler_api_module_file_share_next,
    .file_share_accept = scheduler_api_module_file_share_accept,
    .file_share_reject = scheduler_api_module_file_share_reject,
    .memory_allocate_pages = scheduler_api_module_memory_allocate_pages,
    .memory_free_pages = scheduler_api_module_memory_free_pages,
    .memory_free_pages_range = scheduler_api_module_memory_free_pages_range,
    .memory_get_allocation_size = scheduler_api_module_memory_get_allocation_size,
    .memory_get_stats = scheduler_api_module_memory_get_stats,
    .interruptions_count = scheduler_api_module_interruptions_count,
    .random_next = scheduler_api_module_random_next,
    .clock_get_time = scheduler_api_module_clock_get_time,
    .clock_get_ns = scheduler_api_module_clock_get_ns,
};
