#include "scheduler_api_module.h"
#include "core/name.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_module/task.h"
#include "modules/user/scheduler_module/task_shared_resources.h"
#include "modules/core/display_module/display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "modules/user/random_module/random_module.h"
#include <shared/cpu.h>
#include "core/engine.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/core/interruption_handler_module/interruption_code.h"
#include "modules/core/interruption_handler_module/interruption_handler_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"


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


static void scheduler_api_module_set_functions();


static void scheduler_api_module_on_create() {
    scheduler_api_module_set_functions();
}
static void scheduler_api_module_on_destroy() {
    scheduler_module_api_reset(scheduler_module_get_api());
}


static API void scheduler_api_module_os_name(const char **name, const char **version) {
    if (name) {
        *name = NAME;
    }
    if (version) {
        *version = VERSION_STR;
    }
}
static API bool scheduler_api_module_reset(const uint32_t reset_type) {
    return engine_mark_stop(reset_type);
}

static API __attribute__((noreturn)) void scheduler_api_module_exit(const int64_t code) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    if (task != NULL) {
        task->exit_code = code;
        task->state = task_state_done;
    }
    cpu_interrupts_restore(interrupt_flags);
    while (true) {
        cpu_hlt();
    }
}
static API task_execute_result scheduler_api_module_execute(const char* name, const char* script, const uint64_t script_size, const bool block_untrusted, const uint64_t stdout_fd, const uint64_t stderr_fd, const uint64_t user_args_num, const char** user_args) {
    struct task *parent = scheduler_module_current_task();
    if (parent == NULL) {
        return (task_execute_result){.ok = false, .error = task_execute_error_invalid_stdout};
    }

    file_handle stdout = FILE_HANDLE_INVALID;
    if (stdout_fd != FD_INVALID) {
        stdout = task_files_get_file(&parent->files, stdout_fd);
        if (stdout == FILE_HANDLE_INVALID) {
            return (task_execute_result){.ok = false, .error = task_execute_error_invalid_stdout};
        }
    }

    file_handle stderr = FILE_HANDLE_INVALID;
    if (stderr_fd != FD_INVALID) {
        stderr = task_files_get_file(&parent->files, stderr_fd);
        if (stderr == FILE_HANDLE_INVALID) {
            return (task_execute_result){.ok = false, .error = task_execute_error_invalid_stderr};
        }
    }
    return scheduler_module_register_task(name, script, script_size, stdout, stderr, block_untrusted, user_args_num, user_args);
}
static API bool scheduler_api_module_task_get_representation(const uint64_t pid, task_representation *representation) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = representation != NULL && scheduler_module_get_task_representation(pid, representation);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void scheduler_api_module_tasks_count(uint64_t *tasks_alive_count, uint64_t *tasks_tombstones_counter, uint64_t *tasks_lifetime_count) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (tasks_alive_count) {
        const tasks *tasks = scheduler_module_get_tasks();
        *tasks_alive_count = tasks_count(tasks);
    }
    if (tasks_tombstones_counter) {
        const tasks_tombstones *tasks_tombstones = scheduler_module_get_tasks_tombstones();
        *tasks_tombstones_counter = tasks_tombstones_count(tasks_tombstones);
    }
    if (tasks_lifetime_count) {
        *tasks_lifetime_count = scheduler_module_get_tasks_lifetime_count();
    }
    cpu_interrupts_restore(interrupt_flags);
}
static API uint64_t scheduler_api_module_tasks_list(task_representation *representations, const uint64_t len, const bool include_tombstones) {
    if (representations == NULL || len == 0) {
        return 0;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const tasks *tasks = scheduler_module_get_tasks();
    uint64_t index = 0;
    tasks_iterator iterator = tasks_begin(tasks);
    struct task *task;
    while (tasks_next(tasks, &iterator, NULL, &task) && index < len) {
        representations[index++] = task_get_representation(task);
    }
    if (include_tombstones) {
        const tasks_tombstones *tasks_tombstones = scheduler_module_get_tasks_tombstones();
        tasks_tombstones_iterator tombstones_iterator = tasks_tombstones_begin(tasks_tombstones);
        struct task_tombstone *task_tombstone;
        while (tasks_tombstones_next(tasks_tombstones, &tombstones_iterator, NULL, &task_tombstone) && index < len) {
            representations[index++] = task_tombstone_get_representation(task_tombstone);
        }
    }
    cpu_interrupts_restore(interrupt_flags);
    return index;
}


static API bool scheduler_api_module_service_reserve(const char *name) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    struct task_shared_resources *shared = scheduler_module_get_shared_resources();
    const bool result = task != NULL && service_registry_reserve(&shared->services, task->pid, name);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_service_release() {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    struct task_shared_resources *shared = scheduler_module_get_shared_resources();
    const bool result = task != NULL && service_registry_release(&shared->services, task->pid);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API uint64_t scheduler_api_module_service_find(const char *name) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const struct task_shared_resources *shared = scheduler_module_get_shared_resources();
    const uint64_t result = task == NULL ? 0 : service_registry_find(&shared->services, name);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static API bool scheduler_api_module_display_book_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && tab != DISPLAY_MODULE_KERNEL_TAB && task_shared_resources_book_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_display_release_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_release_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void scheduler_api_module_display_get_current_tab(bool *visible, uint64_t *tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t current_tab = display_module_get_tab();
    const bool current_tab_visible = task_shared_resources_owns_tab(scheduler_module_get_shared_resources(), scheduler_module_current_task()->pid, current_tab);
    if (visible) {
        *visible = current_tab_visible;
    }
    if (tab && current_tab_visible) {
        *tab = current_tab;
    }
    cpu_interrupts_restore(interrupt_flags);
}
static API bool scheduler_api_module_console_write(const uint64_t tab, const uint64_t size, const char *data, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && (data != NULL || size == 0) && task_shared_resources_owns_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    if (result) {
        display_module_write((uint16_t)tab, color, data, size);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_console_flush(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_owns_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    if (result) {
        display_module_flush((uint16_t)tab);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_console_set_bg_color(const uint64_t tab, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_owns_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    if (result) {
        display_module_set_bg_color((uint16_t)tab, color);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API uint32_t scheduler_api_module_graphics_width() {
    return graphics_module_fb_width();
}
static API uint32_t scheduler_api_module_graphics_height() {
    return graphics_module_fb_height();
}
static API uint32_t scheduler_api_module_graphics_pitch() {
    return graphics_module_fb_pitch();
}
static API uint64_t scheduler_api_module_graphics_size() {
    return graphics_module_fb_size();
}
static API bool scheduler_api_module_graphics_put_pixels(const uint64_t tab, const uint32_t *pixels) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    bool result = task != NULL && task_shared_resources_owns_tab(scheduler_module_get_shared_resources(), task->pid, tab);
    if (result) {
        result = display_module_put_pixels((uint16_t)tab, pixels);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static API uint64_t scheduler_api_module_file_open(const char *path, const file_mode mode) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const uint64_t result = task == NULL ? 0 : task_files_open(&task->files, path, mode);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_file_close(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_files_close(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API int64_t scheduler_api_module_file_read(const uint64_t fd, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const int64_t result = task == NULL ? -1 : task_files_read(&task->files, fd, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API int64_t scheduler_api_module_file_write(const uint64_t fd, const uint64_t size, const void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const int64_t result = task == NULL ? -1 : task_files_write(&task->files, fd, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API int64_t scheduler_api_module_file_seek(const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const int64_t result = task == NULL ? -1 : task_files_seek(&task->files, fd, offset, origin);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API uint64_t scheduler_api_module_file_size(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const uint64_t result = task == NULL ? 0 : task_files_size(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API const void* scheduler_api_module_file_direct_read(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const void *result = task == NULL ? NULL : task_files_direct_read(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void* scheduler_api_module_file_direct_write(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    void *result = task == NULL ? NULL : task_files_direct_write(&task->files, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_file_share(const uint64_t target_pid, const uint64_t count, const uint64_t *fds) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = scheduler_module_file_share(target_pid, count, fds);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_file_share_accept(const uint64_t source_pid, const uint64_t offer_id, const uint64_t count, uint64_t *fds) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = scheduler_module_file_share_accept(source_pid, offer_id, count, fds);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_file_share_reject(const uint64_t source_pid, const uint64_t offer_id) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = scheduler_module_file_share_reject(source_pid, offer_id);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void scheduler_api_module_files_count(uint64_t *files_opened_count, uint64_t *files_lifetime_count) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (files_opened_count) {
        const open_files *open_files = disk_module_get_open_files();
        *files_opened_count = open_files_count(open_files);
    }
    if (files_lifetime_count) {
        *files_lifetime_count = disk_module_files_lifetime_count();
    }
    cpu_interrupts_restore(interrupt_flags);
}




static API void* scheduler_api_module_memory_allocate_pages(const uint64_t pages_num) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    void *result = task == NULL ? NULL : task_memory_allocate_pages(&task->memory, pages_num);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_memory_free_pages(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_memory_free_pages(&task->memory, ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_api_module_memory_free_pages_range(void *ptr, const uint64_t size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_memory_free_pages_range(&task->memory, ptr, size);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API uint64_t scheduler_api_module_memory_get_allocation_size(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const uint64_t result = task == NULL ? 0 : task_memory_get_allocation_size(&task->memory, ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void scheduler_api_module_memory_get_stats(uint64_t *used, uint64_t *total) {
    if (used == NULL && total == NULL) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    uint64_t u, t;
    memory_module_get_stats(&u, &t);
    if (used) {
        *used = u;
    }
    if (total) {
        *total = t;
    }
    cpu_interrupts_restore(interrupt_flags);
}



static API void scheduler_api_module_interruptions_count(uint64_t *calls_count_arr) {
    if (calls_count_arr == NULL) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    for (uint64_t i = 0; i < INTERRUPTION_CODES_NUM; i++) {
        calls_count_arr[i] = interruption_handler_module_calls_count(i);
    }
    cpu_interrupts_restore(interrupt_flags);
}


static API void scheduler_api_module_random_next(const uint64_t size, void *output) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    random_module_next(output, size);
    cpu_interrupts_restore(interrupt_flags);
}


static API void scheduler_api_module_clock_get_time(clock_time *time) {
    if (time == NULL) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    clock_dumb_get_time(time);
    cpu_interrupts_restore(interrupt_flags);
}
static API void scheduler_api_module_clock_get_ns(uint64_t *ns) {
    if (ns == NULL) {
        return;
    }
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    clock_dumb_get_ns(ns);
    cpu_interrupts_restore(interrupt_flags);
}


static void scheduler_api_module_set_functions() {
    api *table = scheduler_module_get_api();
    scheduler_module_api_reset(table);
    table->os_name = scheduler_api_module_os_name;
    table->reset = scheduler_api_module_reset;
    table->exit = scheduler_api_module_exit;
    table->execute = scheduler_api_module_execute;
    table->task_get_representation = scheduler_api_module_task_get_representation;
    table->tasks_count = scheduler_api_module_tasks_count;
    table->tasks_list = scheduler_api_module_tasks_list;
    table->service_reserve = scheduler_api_module_service_reserve;
    table->service_release = scheduler_api_module_service_release;
    table->service_find = scheduler_api_module_service_find;
    table->display_book_tab = scheduler_api_module_display_book_tab;
    table->display_release_tab = scheduler_api_module_display_release_tab;
    table->display_get_current_tab = scheduler_api_module_display_get_current_tab;
    table->console_write = scheduler_api_module_console_write;
    table->console_flush = scheduler_api_module_console_flush;
    table->console_set_bg_color = scheduler_api_module_console_set_bg_color;
    table->graphics_width = scheduler_api_module_graphics_width;
    table->graphics_height = scheduler_api_module_graphics_height;
    table->graphics_pitch = scheduler_api_module_graphics_pitch;
    table->graphics_size = scheduler_api_module_graphics_size;
    table->graphics_put_pixels = scheduler_api_module_graphics_put_pixels;
    table->file_open = scheduler_api_module_file_open;
    table->file_close = scheduler_api_module_file_close;
    table->file_read = scheduler_api_module_file_read;
    table->file_write = scheduler_api_module_file_write;
    table->file_seek = scheduler_api_module_file_seek;
    table->file_size = scheduler_api_module_file_size;
    table->file_direct_read = scheduler_api_module_file_direct_read;
    table->file_direct_write = scheduler_api_module_file_direct_write;
    table->file_share = scheduler_api_module_file_share;
    table->file_share_accept = scheduler_api_module_file_share_accept;
    table->file_share_reject = scheduler_api_module_file_share_reject;
    table->files_count = scheduler_api_module_files_count;
    table->memory_allocate_pages = scheduler_api_module_memory_allocate_pages;
    table->memory_free_pages = scheduler_api_module_memory_free_pages;
    table->memory_free_pages_range = scheduler_api_module_memory_free_pages_range;
    table->memory_get_allocation_size = scheduler_api_module_memory_get_allocation_size;
    table->memory_get_stats = scheduler_api_module_memory_get_stats;
    table->interruptions_count = scheduler_api_module_interruptions_count;
    table->random_next = scheduler_api_module_random_next;
    table->clock_get_time = scheduler_api_module_clock_get_time;
    table->clock_get_ns = scheduler_api_module_clock_get_ns;
}
