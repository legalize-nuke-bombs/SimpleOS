//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "task.h"
#include "task_frame.h"
#include "service_registry.h"
#include "tab_registry.h"
#include "file_offers.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "modules/user/clock_smart_module/clock_smart_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include <kernel/memory/page_size.h>
#include <kernel/api.h>
#include "core/engine.h"
#include <shared/cpu.h>


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module, &integrity_module, &config_module, &disk_module, &memory_module, &clock_smart_module)
};
// TODO: Add one general resource-limit subsystem covering live tasks, open files, pages and parent-owned child records.
struct scheduler_module {
    struct user_module base;
    tasks tasks;
    uint64_t tasks_counter;
    uint64_t current_pid;
    void *idle_frame;
    bool block_untrusted;
    const api *api;
} scheduler_module;


static void* scheduler_module_elf_allocate(uint64_t size);
static void scheduler_module_elf_free(void *memory, uint64_t size);
static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_save_current(void *interrupted_frame);
static void scheduler_module_detach_children(struct task *task);
static void scheduler_module_reap_done();
static struct task *scheduler_module_find_next();
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args);


static void scheduler_module_on_create() {
    scheduler_module.api = nullptr;
    service_registry_create();
    tab_registry_create();
    file_offers_create();
    tasks_create(&scheduler_module.tasks);
    if (config_module_get_bool("block_untrusted", false, &scheduler_module.block_untrusted) != setting_status_ok) {
        LOG(WARN, "Scheduler module failed to get block_untrusted setting, fallback to %d", scheduler_module.block_untrusted);
    }
    LOG(INFO, "Scheduler module block_untrusted=%d", scheduler_module.block_untrusted);
    if (!timer_module_subscribe(&scheduler_module, scheduler_module_handle_tick)) {
        PANIC(scheduler_module_vtable.base.name, "Failed to subscribe to timer");
    }
}
static void scheduler_module_on_destroy() {
    timer_module_unsubscribe(&scheduler_module);
    tasks_iterator iterator = tasks_begin(&scheduler_module.tasks);
    struct task *task;
    while (tasks_next(&scheduler_module.tasks, &iterator, nullptr, &task)) {
        scheduler_module_detach_children(task);
        task_destroy(task);
    }
    tasks_destroy(&scheduler_module.tasks);
    file_offers_destroy();
    tab_registry_destroy();
    service_registry_destroy();
}


task_execute_result scheduler_module_register_task(const uint64_t parent_pid, const char *name, const void *data, const uint64_t size, const bool block_untrusted, const uint64_t *stdio, const uint64_t user_args_num, const char **user_args) {
    task_execute_result result = {.ok = false, .error = task_execute_error_memory_error};
    struct elf_image image = {0};
    struct task task;
    bool task_ready = false;
    bool published = false;
    if (data == nullptr || size == 0 || scheduler_module.api == nullptr) {
        result.error = task_execute_error_invalid_argument;
        return result;
    }
    LOG(INFO, "Scheduler module is loading task name=%s...", name ? name : "(null)");

    const char *trusted_name = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && trusted_name == nullptr) {
        LOG(INFO, "Schedule module blocked untrusted task %s", name ? name : "(null)");
        result.error = task_execute_error_untrusted;
        goto done;
    }

    const struct elf_allocator allocator = {
        .allocate = scheduler_module_elf_allocate,
        .free = scheduler_module_elf_free,
    };
    const enum elf_status status = elf_image_create(&image, data, size, MEMORY_PAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        LOG(status == elf_status_memory_error ? WARN : INFO, "Schedule module failed to create elf_image for task %s status=%u", name ? name : "(null)", (uint32_t)status);
        if (status == elf_status_unsupported_image) {
            result.error = task_execute_error_unsupported_image;
        }
        else if (status == elf_status_memory_error) {
            result.error = task_execute_error_memory_error;
        }
        else {
            result.error = task_execute_error_invalid_image;
        }
        goto done;
    }

    if (!task_create(&task, name, &image, trusted_name, scheduler_module.api, user_args_num, user_args, &result.error)) {
        goto done;
    }
    task_ready = true;

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *parent = parent_pid ? tasks_get_ptr(&scheduler_module.tasks, &parent_pid) : nullptr;
    if (parent_pid && (parent == nullptr || task_state_is_finished(parent->state))) {
        result.error = task_execute_error_invalid_parent;
    }
    else if (scheduler_module.tasks_counter == UINT64_MAX) {
        result.error = task_execute_error_pid_exhausted;
    }
    else {
        file_error stdio_error = file_error_ok;
        if (stdio) {
            stdio_error = parent ? task_files_clone_stdio(&task.files, &parent->files, stdio) : file_error_bad_descriptor;
        }
        if (stdio_error != file_error_ok) {
            result.error = stdio_error == file_error_memory ? task_execute_error_memory_error : task_execute_error_invalid_stdio;
        }
        else {
            const uint64_t pid = scheduler_module.tasks_counter + 1;
            task.pid = pid;
            task.parent_pid = parent_pid;
            task_frame_start_args(task.frame)->pid = pid;
            if (parent && !child_records_try_add(&parent->children, &pid, (child_record){0})) {
                result.error = task_execute_error_memory_error;
            }
            else if (!tasks_try_add(&scheduler_module.tasks, &pid, task)) {
                if (parent_pid) {
                    parent = tasks_get_ptr(&scheduler_module.tasks, &parent_pid);
                    if (parent) {
                        child_records_remove(&parent->children, &pid);
                    }
                }
                result.error = task_execute_error_memory_error;
            }
            else {
                scheduler_module.tasks_counter = pid;
                result = (task_execute_result){.ok = true, .pid = pid};
                published = true;
            }
        }
    }
    cpu_interrupts_restore(interrupt_flags);

done:
    if (task_ready && !published) {
        task.pid = 0;
        task_destroy(&task);
    }
    elf_image_destroy(&image);
    if (result.ok) {
        LOG(INFO, "Scheduler module registered task pid=%llu trusted=%s", (unsigned long long)result.pid, trusted_name ? trusted_name : "untrusted");
    }
    return result;
}


static void scheduler_module_handle_tick(void *listener, void *context) {
    const struct timer_callback_args *args = context;
    if (args->interrupted_frame == nullptr) {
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
    if (current == nullptr) {
        PANIC(scheduler_module_vtable.base.name, "Current task not found");
    }

    task_save_state(current, interrupted_frame);
    if (current->state != task_state_finished && current->state != task_state_sleeping) {
        current->state = task_state_interrupted;
    }
}
static void scheduler_module_detach_children(struct task *task) {
    child_records_iterator iterator = child_records_begin(&task->children);
    const uint64_t *child_pid;
    child_record *record;
    while (child_records_next(&task->children, &iterator, &child_pid, &record)) {
        if (record->finished) {
            continue;
        }
        struct task *child = tasks_get_ptr(&scheduler_module.tasks, child_pid);
        if (child && child->parent_pid == task->pid) {
            child->parent_pid = 0;
        }
    }
}
// TODO: Move task destruction out of timer IRQ.
static void scheduler_module_reap_done() {
    tasks_iterator iterator = tasks_begin(&scheduler_module.tasks);
    struct task *task;
    while (tasks_next(&scheduler_module.tasks, &iterator, nullptr, &task)) {
        if (task->state != task_state_finished || task->pid == scheduler_module.current_pid) {
            continue;
        }

        const uint64_t task_pid = task->pid;
        const int64_t task_exit_code = task->exit_code;
        if (task->parent_pid) {
            struct task *parent = tasks_get_ptr(&scheduler_module.tasks, &task->parent_pid);
            if (parent) {
                child_record *record = child_records_get_ptr(&parent->children, &task_pid);
                if (record == nullptr) {
                    PANIC(scheduler_module_vtable.base.name, "Child exit record not found");
                }
                record->exit_code = task_exit_code;
                record->finished = true;
            }
        }

        scheduler_module_detach_children(task);
        task_destroy(task);
        tasks_remove(&scheduler_module.tasks, &task_pid);
        LOG(INFO, "Scheduler module finished task pid=%llu with exit code %lld", (unsigned long long)task_pid, (long long)task_exit_code);
    }
}
// TODO: Use a ready queue for next-task selection.
static struct task *scheduler_module_find_next() {
    if (!engine_is_running()) {
        return nullptr;
    }

    struct task *first = nullptr;
    bool after_current = scheduler_module.current_pid == 0;
    uint64_t now = 0;
    bool now_valid = false;
    tasks_iterator iterator = tasks_begin(&scheduler_module.tasks);
    struct task *task;
    while (tasks_next(&scheduler_module.tasks, &iterator, nullptr, &task)) {
        if (task->state == task_state_sleeping) {
            if (!now_valid) {
                now_valid = clock_dumb_get_ns(&now);
            }
            if (now_valid && now >= task->wake_ns) {
                task->state = task_state_interrupted;
            }
        }
        if (task->state == task_state_created || task->state == task_state_interrupted) {
            if (after_current) {
                return task;
            }
            if (first == nullptr) {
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
    if (next == nullptr) {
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
        LOG(INFO, "Scheduler module starting task: pid=%llu", (unsigned long long)next->pid);
    }
    *args->next_frame = task_prepare_restore(next);
}


static void* scheduler_module_elf_allocate(const uint64_t size) {
    return heap_module_allocate(size);
}
static void scheduler_module_elf_free(void *memory, const uint64_t size) {
    heap_module_free(memory);
}


struct task* scheduler_module_current_task() {
    if (scheduler_module.current_pid == 0) {
        return nullptr;
    }
    return tasks_get_ptr(&scheduler_module.tasks, &scheduler_module.current_pid);
}
struct task *scheduler_module_get_task(const uint64_t pid) {
    return tasks_get_ptr(&scheduler_module.tasks, &pid);
}
bool scheduler_module_push_input(const uint64_t pid, const input_event *event) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == nullptr || task_state_is_finished(task->state) || event == nullptr) {
        return false;
    }
    input_queue_push(&task->input, *event);
    return true;
}


child_exit_result scheduler_module_take_any_child_exit(child_exit *exit) {
    if (exit == nullptr) {
        return child_exit_no_child;
    }
    struct task *parent = scheduler_module_current_task();
    if (parent == nullptr) {
        return child_exit_no_child;
    }

    child_records_iterator iterator = child_records_begin(&parent->children);
    const uint64_t *pid;
    child_record *record;
    while (child_records_next(&parent->children, &iterator, &pid, &record)) {
        if (!record->finished) {
            continue;
        }
        *exit = (child_exit){.pid = *pid, .exit_code = record->exit_code};
        const uint64_t finished_pid = *pid;
        child_records_remove(&parent->children, &finished_pid);
        return child_exit_taken;
    }
    return child_records_count(&parent->children) ? child_exit_not_ready : child_exit_no_child;
}
child_exit_result scheduler_module_take_specific_child_exit(const uint64_t pid, child_exit *exit) {
    if (pid == 0 || exit == nullptr) {
        return child_exit_no_child;
    }
    struct task *parent = scheduler_module_current_task();
    if (parent == nullptr) {
        return child_exit_no_child;
    }

    child_record *record = child_records_get_ptr(&parent->children, &pid);
    if (record == nullptr) {
        return child_exit_no_child;
    }
    if (!record->finished) {
        return child_exit_not_ready;
    }

    *exit = (child_exit){.pid = pid, .exit_code = record->exit_code};
    child_records_remove(&parent->children, &pid);
    return child_exit_taken;
}


void scheduler_module_set_api(const api *api) {
    scheduler_module.api = api;
}
bool scheduler_module_sleep(const uint64_t ns) {
    uint64_t now;
    if (!clock_dumb_get_ns(&now) || ns > UINT64_MAX - now) {
        return false;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *task = scheduler_module_current_task();
    if (task == nullptr) {
        cpu_interrupts_restore(interrupt_flags);
        return false;
    }
    task->wake_ns = now + ns;
    task->state = task_state_sleeping;
    cpu_interrupts_restore(interrupt_flags);

    while (task->state == task_state_sleeping) {
        cpu_pause();
    }
    return true;
}
