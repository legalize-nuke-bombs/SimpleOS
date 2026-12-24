//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "task.h"
#include "task_shared_resources.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tdict.h>
#include <shared/hash.h>
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "modules/user/random_module/random_module.h"
#include "modules/core/display_module/display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "../memory_module/mpage.h"
#include "api.h"
#include "core/version.h"
#include "core/engine.h"
#include <shared/cpu.h>
#include "modules/user/keyboard_module/keyboard_module.h"


static uint64_t tasks_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool tasks_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
DEFINE_TDICT(tasks, uint64_t, struct task, tasks_hash_fn, tasks_equals_fn, heap_module_allocate, heap_module_free);


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module, &integrity_module, &config_module, &disk_module, &memory_module, &random_module, &keyboard_module)
};
struct scheduler_module {
    struct user_module base;
    tasks tasks;
    struct task_shared_resources shared_resources;
    uint64_t tasks_counter;
    uint64_t current_pid;
    void *idle_frame;
    bool block_untrusted;
    api api;
} scheduler_module;


static void scheduler_module_api_create();
static void* scheduler_module_elf_allocate(uint64_t size);
static void scheduler_module_elf_free(void *memory, uint64_t size);
static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_save_current(void *interrupted_frame);
static void scheduler_module_reap_done();
static struct task *scheduler_module_find_next();
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args);
static void scheduler_module_handle_key_event(void *listener, void *context);
static void scheduler_module_handle_tab_switched(void *listener, void *context);
static bool scheduler_module_push_event(uint64_t pid, const event *e);


static void scheduler_module_on_create() {
    scheduler_module_api_create();
    task_shared_resources_create(&scheduler_module.shared_resources);
    tasks_create(&scheduler_module.tasks);
    if (config_module_get_bool("block_untrusted", false, &scheduler_module.block_untrusted) != setting_status_ok) {
        LOG(WARN, "Scheduler module failed to get block_untrusted setting, fallback to %d", scheduler_module.block_untrusted);
    }
    LOG(INFO, "Scheduler module block_untrusted=%d", scheduler_module.block_untrusted);
    timer_module_subscribe(&scheduler_module, scheduler_module_handle_tick);
    keyboard_module_key_event_subscribe(&scheduler_module, scheduler_module_handle_key_event);
    display_module_on_tab_switched_subscribe(&scheduler_module, scheduler_module_handle_tab_switched);
}
static void scheduler_module_on_destroy() {
    display_module_on_tab_switched_unsubscribe(&scheduler_module);
    keyboard_module_key_event_unsubscribe(&scheduler_module);
    timer_module_unsubscribe(&scheduler_module);
    tasks_iterator it = tasks_begin(&scheduler_module.tasks);
    tasks_node node;
    while (tasks_next(&scheduler_module.tasks, &it, &node)) {
        struct task *task = node.value;
        task_shared_resources_release_all(&scheduler_module.shared_resources, task->pid);
        task_destroy(task);
    }
    tasks_destroy(&scheduler_module.tasks);
}


execute_status scheduler_module_register_task(const char *name, const void *data, const uint64_t size, const uint64_t parent, const bool block_untrusted, const uint64_t args_num, const char **args) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const enum logger_level rejection_log_level = parent == 0 ? WARN : INFO;
    execute_status result = execute_status_ok;
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t pid = scheduler_module.tasks_counter + 1;
    LOG(INFO, "Scheduler module is trying to register task name=%s pid=%llu...", name, pid);

    const struct integrity_result integrity_result = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && !integrity_result.trusted) {
        LOG(rejection_log_level, "Schedule module blocked untrusted task %s", name);
        result = execute_status_untrusted;
        goto done;
    }

    const struct elf_allocator allocator = {
        .allocate = scheduler_module_elf_allocate,
        .free = scheduler_module_elf_free,
    };
    struct elf_image image;
    const enum elf_status status = elf_image_create(&image, data, size, MPAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        LOG(status == elf_status_memory_error ? WARN : rejection_log_level, "Schedule module failed to create elf_image for task %s status=%llu", name, status);
        if (status == elf_status_unsupported_image) {
            result = execute_status_unsupported_image;
        }
        else if (status == elf_status_memory_error) {
            result = execute_status_memory_error;
        }
        else {
            result = execute_status_invalid_image;
        }
        goto done;
    }

    if (!tasks_try_add(&scheduler_module.tasks, &pid, (struct task){0})) {
        LOG(WARN, "Scheduler module failed to register task %s: out of memory", name);
        elf_image_destroy(&image);
        result = execute_status_memory_error;
        goto done;
    }

    struct task *task = tasks_get_ptr(&scheduler_module.tasks, &pid);
    if (!task_create(task, pid, name, parent, image, integrity_result, &scheduler_module.api, args_num, args)) {
        LOG(WARN, "Scheduler module failed to create task %s: out of memory", name);
        tasks_remove(&scheduler_module.tasks, &pid);
        elf_image_destroy(&image);
        result = execute_status_memory_error;
        goto done;
    }

    LOG(INFO, "Scheduler module registered task name=%s pid=%llu trusted=%s args_num=%llu", name, pid, integrity_result.trusted ? integrity_result.trusted_name : "untrusted", args_num);
    scheduler_module.tasks_counter++;

done:
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static void scheduler_module_handle_tick(void *listener, void *context) {
    const struct timer_callback_args *args = context;
    if (args->interrupted_frame == NULL) {
        PANIC(scheduler_module_vtable.base.name, "Timer tick has no interrupted frame");
    }

    scheduler_module_save_current(args->interrupted_frame);
    scheduler_module_reap_done();
    struct task *next = scheduler_module_find_next();
    scheduler_module_resume_next(next, args);
}


static void scheduler_module_save_current(void *interrupted_frame) {
    if (scheduler_module.current_pid == 0) {
        scheduler_module.idle_frame = interrupted_frame;
        return;
    }

    struct task *current = tasks_get_ptr(&scheduler_module.tasks, &scheduler_module.current_pid);
    if (current == NULL) {
        PANIC(scheduler_module_vtable.base.name, "Current task not found");
    }

    task_save_state(current, interrupted_frame);
    if (current->state != task_state_done) {
        current->state = task_state_interrupted;
    }
}
static void scheduler_module_reap_done() {
    tasks_iterator it = tasks_begin(&scheduler_module.tasks);
    tasks_node node;
    while (tasks_next(&scheduler_module.tasks, &it, &node)) {
        struct task *task = node.value;
        if (task->state != task_state_done || task->pid == scheduler_module.current_pid) {
            continue;
        }

        const uint64_t task_pid = task->pid;
        const int64_t task_exit_code = task->exit_code;
        LOG(INFO, "Scheduler module finished task pid=%llu with exit code %llu", task_pid, task_exit_code);

        task_shared_resources_release_all(&scheduler_module.shared_resources, task_pid);
        task_destroy(task);
        tasks_remove(&scheduler_module.tasks, &task_pid);
    }
}
static struct task *scheduler_module_find_next() {
    if (!engine_is_running()) {
        return NULL;
    }

    struct task *first = NULL;
    bool after_current = scheduler_module.current_pid == 0;
    tasks_iterator it = tasks_begin(&scheduler_module.tasks);
    tasks_node node;
    while (tasks_next(&scheduler_module.tasks, &it, &node)) {
        struct task *task = node.value;
        if (task->state == task_state_created || task->state == task_state_interrupted) {
            if (after_current) {
                return task;
            }
            if (first == NULL) {
                first = task;
            }
        }
        if (task->pid == scheduler_module.current_pid) {
            after_current = true;
        }
    }
    return first;
}
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args) {
    if (next == NULL) {
        scheduler_module.current_pid = 0;
        *args->next_frame = scheduler_module.idle_frame;
        *args->next_frame_is_initial = false;
        return;
    }

    const bool initial = next->state == task_state_created;
    next->state = task_state_running;
    scheduler_module.current_pid = next->pid;
    *args->next_frame_is_initial = initial;
    if (initial) {
        LOG(INFO, "Scheduler module starting task: pid=%llu", next->pid);
    }
    *args->next_frame = task_prepare_restore(next);
}


static void* scheduler_module_elf_allocate(const uint64_t size) {
    return heap_module_allocate(size);
}
static void scheduler_module_elf_free(void *memory, const uint64_t size) {
    heap_module_free(memory);
}


static struct task* scheduler_module_current_task() {
    if (scheduler_module.current_pid == 0) {
        return NULL;
    }
    return tasks_get_ptr(&scheduler_module.tasks, &scheduler_module.current_pid);
}




static bool scheduler_module_push_event(const uint64_t pid, const event *e) {
    struct task *task = tasks_get_ptr(&scheduler_module.tasks, &pid);
    if (task == NULL) {
        return false;
    }
    event_queue *event_queue = &task->event_queue;
    if (event_queue_full(event_queue)) {
        event_queue_pop_front(event_queue);
    }
    return event_queue_push(event_queue, e);
}
static void scheduler_module_handle_key_event(void *listener, void *context) {
    const uint64_t interrupt_flag = cpu_interrupts_disable();

    const struct keyboard_key_event_callback_args *args = context;
    const event e = {
        .type = event_type_key,
        .key = {
            .code = args->code,
            .key = args->key,
            .down = args->down,
            .repeat = args->repeat,
        }
    };
    const struct task_shared_resources *shared_resources = &scheduler_module.shared_resources;
    const uint64_t pid = shared_resources->tab_owners[display_module_get_tab()];
    scheduler_module_push_event(pid, &e);

    cpu_interrupts_restore(interrupt_flag);
}
static void scheduler_module_handle_tab_switched(void *listener, void *context) {
    const uint64_t interrupt_flag = cpu_interrupts_disable();

    const struct display_on_tab_switched_callback_args *args = context;
    const uint64_t old_tab = args->old_tab;
    const uint64_t new_tab = args->new_tab;
    const struct task_shared_resources *shared_resources = &scheduler_module.shared_resources;
    const uint64_t old_active_owner = shared_resources->tab_owners[old_tab];
    const uint64_t new_active_owner = shared_resources->tab_owners[new_tab];
    const bool local_switch = (old_active_owner == new_active_owner);

    if (old_active_owner) {
        const event e = {
            .type = event_type_tab_switched,
            .tab_switched = {
                .old_tab_visible = true,
                .old_tab = old_tab,
                .new_tab_visible = local_switch,
                .new_tab = local_switch ? new_tab : 0,
            }
        };
        scheduler_module_push_event(old_active_owner, &e);
    }
    if (new_active_owner && !local_switch) {
        const event e = {
            .type = event_type_tab_switched,
            .tab_switched = {
                .old_tab_visible = local_switch,
                .old_tab = local_switch ? old_tab : 0,
                .new_tab_visible = true,
                .new_tab = new_tab
            }
        };
        scheduler_module_push_event(new_active_owner, &e);
    }

    cpu_interrupts_restore(interrupt_flag);
}





// TODO чето большим стал модуль мб както декомпозировать как будто как минимум это легко достаточно будет в отдельный вынести
static API const char* scheduler_module_api_os_name() {
    return "SimpleOS";
}
static API const char* scheduler_module_api_os_version() {
    return VERSION_STR;
}
static API __attribute__((noreturn)) void scheduler_module_api_exit(const int64_t code) {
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
static API execute_status scheduler_module_api_execute(const char* name, const char* script, const uint64_t script_size, const bool block_untrusted, const uint64_t args_num, const char** args) {
    return scheduler_module_register_task(name, script, script_size, scheduler_module_current_task()->pid, block_untrusted, args_num, args);
}


static API bool scheduler_module_api_display_book_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && tab != DISPLAY_MODULE_KERNEL_TAB && task_shared_resources_book_tab(&scheduler_module.shared_resources, task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_module_api_display_release_tab(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_release_tab(&scheduler_module.shared_resources, task->pid, tab);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API void scheduler_module_api_display_get_current_tab(bool *visible, uint64_t *tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint64_t current_tab = display_module_get_tab();
    const bool current_tab_visible = task_shared_resources_owns_tab(&scheduler_module.shared_resources, scheduler_module_current_task()->pid, current_tab);
    if (visible) {
        *visible = current_tab_visible;
    }
    if (tab && current_tab_visible) {
        *tab = current_tab;
    }
    cpu_interrupts_restore(interrupt_flags);
}
static API bool scheduler_module_api_console_print(const uint64_t tab, const char *message, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && message != NULL && task_shared_resources_owns_tab(&scheduler_module.shared_resources, task->pid, tab);
    if (result) {
        display_module_print((uint16_t)tab, color, message);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_module_api_console_flush(const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_owns_tab(&scheduler_module.shared_resources, task->pid, tab);
    if (result) {
        display_module_flush((uint16_t)tab);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_module_api_console_set_bg_color(const uint64_t tab, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_shared_resources_owns_tab(&scheduler_module.shared_resources, task->pid, tab);
    if (result) {
        display_module_set_bg_color((uint16_t)tab, color);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API uint32_t scheduler_module_api_graphics_width() {
    return graphics_module_fb_width();
}
static API uint32_t scheduler_module_api_graphics_height() {
    return graphics_module_fb_height();
}
static API uint32_t scheduler_module_api_graphics_pitch() {
    return graphics_module_fb_pitch();
}
static API uint64_t scheduler_module_api_graphics_size() {
    return graphics_module_fb_size();
}
static API bool scheduler_module_api_graphics_put_pixels(const uint64_t tab, const uint32_t *bb) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    bool result = task != NULL && task_shared_resources_owns_tab(&scheduler_module.shared_resources, task->pid, tab);
    if (result) {
        result = display_module_put_pixels((uint16_t)tab, bb);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static API uint64_t scheduler_module_api_file_open(const char *path) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const uint64_t result = task == NULL ? 0 : task_resources_file_open(&task->resources, path);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_module_api_file_close(const uint64_t fd) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_resources_file_close(&task->resources, fd);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API int64_t scheduler_module_api_file_read(const uint64_t fd, const uint64_t size, void *buffer) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const int64_t result = task == NULL ? -1 : task_resources_file_read(&task->resources, fd, size, buffer);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API int64_t scheduler_module_api_file_seek(const uint64_t fd, const int64_t offset, const file_seek_origin origin) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const struct task *task = scheduler_module_current_task();
    const int64_t result = task == NULL ? -1 : task_resources_file_seek(&task->resources, fd, offset, origin);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static API void* scheduler_module_api_memory_allocate_pages(const uint64_t pages_num) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    void *result = task == NULL ? NULL : task_resources_allocate_pages(&task->resources, pages_num);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static API bool scheduler_module_api_memory_free_pages(void *ptr) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    const bool result = task != NULL && task_resources_free_pages(&task->resources, ptr);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static API void scheduler_module_api_random_next(const uint64_t size, void *output) {
    random_module_next(output, size);
}


static API bool scheduler_module_api_event_queue_pop(event *output) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();

    struct task *task = scheduler_module_current_task();
    event_queue *event_queue = &task->event_queue;
    const event *event = event_queue_front(event_queue);
    if (event == NULL) {
        cpu_interrupts_restore(interrupt_flags);
        return false;
    }

    if (output) {
        *output = *event;
    }
    event_queue_pop_front(event_queue);

    cpu_interrupts_restore(interrupt_flags);
    return true;
}


static void scheduler_module_api_create() {
    scheduler_module.api = (api){
        .os_name = scheduler_module_api_os_name,
        .os_version = scheduler_module_api_os_version,
        .exit = scheduler_module_api_exit,
        .execute = scheduler_module_api_execute,
        .display_book_tab = scheduler_module_api_display_book_tab,
        .display_release_tab = scheduler_module_api_display_release_tab,
        .display_get_current_tab = scheduler_module_api_display_get_current_tab,
        .console_print = scheduler_module_api_console_print,
        .console_flush = scheduler_module_api_console_flush,
        .console_set_bg_color = scheduler_module_api_console_set_bg_color,
        .graphics_width = scheduler_module_api_graphics_width,
        .graphics_height = scheduler_module_api_graphics_height,
        .graphics_pitch = scheduler_module_api_graphics_pitch,
        .graphics_size = scheduler_module_api_graphics_size,
        .graphics_put_pixels = scheduler_module_api_graphics_put_pixels,
        .file_open = scheduler_module_api_file_open,
        .file_close = scheduler_module_api_file_close,
        .file_read = scheduler_module_api_file_read,
        .file_seek = scheduler_module_api_file_seek,
        .memory_allocate_pages = scheduler_module_api_memory_allocate_pages,
        .memory_free_pages = scheduler_module_api_memory_free_pages,
        .random_next = scheduler_module_api_random_next,
        .event_queue_pop = scheduler_module_api_event_queue_pop
    };
}
