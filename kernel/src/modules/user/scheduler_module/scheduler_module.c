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
#include "port_registry.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <kernel/page_size.h>
#include <kernel/api.h>
#include <kernel/file_descriptor.h>
#include "core/engine.h"
#include <shared/cpu.h>
#include <shared/memory.h>


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module, &integrity_module, &config_module, &disk_module, &memory_module)
};
// TODO: Add one general resource-limit subsystem covering live tasks, open files, pages and pending file offers.
struct scheduler_module {
    struct user_module base;
    tasks tasks;
    uint64_t tasks_counter;
    uint64_t current_pid;
    void *idle_frame;
    bool block_untrusted;
    api api;
} scheduler_module;


static void* scheduler_module_elf_allocate(uint64_t size);
static void scheduler_module_elf_free(void *memory, uint64_t size);
static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_save_current(void *interrupted_frame);
static void scheduler_module_detach_children(struct task *task);
static void scheduler_module_reap_done();
static bool scheduler_module_valid_output(uint64_t pid);
static struct task *scheduler_module_find_next();
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args);


static void scheduler_module_on_create() {
    scheduler_module_api_reset(&scheduler_module.api);
    service_registry_create();
    tab_registry_create();
    port_registry_create();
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
    while (tasks_next(&scheduler_module.tasks, &iterator, NULL, &task)) {
        scheduler_module_detach_children(task);
        task_destroy(task);
    }
    tasks_destroy(&scheduler_module.tasks);
    port_registry_destroy();
    tab_registry_destroy();
    service_registry_destroy();
}


task_execute_result scheduler_module_register_task(const uint64_t parent_pid, const char *name, const void *data, const uint64_t size, const uint64_t stdout_pid, const uint64_t stderr_pid, const bool block_untrusted, const uint64_t user_args_num, const char **user_args) {
    task_execute_result result = {.ok = false, .error = task_execute_error_memory_error};
    struct elf_image image = {0};
    struct task task;
    bool task_ready = false;
    bool published = false;
    LOG(INFO, "Scheduler module is loading task name=%s...", name ? name : "(null)");

    const char *trusted_name = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && trusted_name == NULL) {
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

    if (!task_create(&task, name, &image, trusted_name, stdout_pid, stderr_pid, &scheduler_module.api, user_args_num, user_args, &result.error)) {
        goto done;
    }
    task_ready = true;

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    struct task *parent = parent_pid ? tasks_get_ptr(&scheduler_module.tasks, &parent_pid) : NULL;
    if (parent_pid && (parent == NULL || task_state_is_finished(parent->state))) {
        result.error = task_execute_error_invalid_parent;
    }
    else if (scheduler_module.tasks_counter == UINT64_MAX) {
        result.error = task_execute_error_pid_exhausted;
    }
    else if (!scheduler_module_valid_output(stdout_pid)) {
        result.error = task_execute_error_invalid_stdout;
    }
    else if (!scheduler_module_valid_output(stderr_pid)) {
        result.error = task_execute_error_invalid_stderr;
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
    if (!task_state_is_finished(current->state)) {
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
    while (tasks_next(&scheduler_module.tasks, &iterator, NULL, &task)) {
        if (task->state != task_state_finished || task->pid == scheduler_module.current_pid) {
            continue;
        }

        const uint64_t task_pid = task->pid;
        const int64_t task_exit_code = task->exit_code;
        if (task->parent_pid) {
            struct task *parent = tasks_get_ptr(&scheduler_module.tasks, &task->parent_pid);
            if (parent) {
                child_record *record = child_records_get_ptr(&parent->children, &task_pid);
                if (record == NULL) {
                    PANIC(scheduler_module_vtable.base.name, "Child exit record not found");
                }
                record->exit_code = task_exit_code;
                record->finished = true;
            }
        }

        // TODO: Remove file offers targeting task_pid from other tasks.
        scheduler_module_detach_children(task);
        task_destroy(task);
        tasks_remove(&scheduler_module.tasks, &task_pid);
        LOG(INFO, "Scheduler module finished task pid=%llu with exit code %lld", (unsigned long long)task_pid, (long long)task_exit_code);
    }
}
// TODO: Use a ready queue for next-task selection.
static struct task *scheduler_module_find_next() {
    if (!engine_is_running()) {
        return NULL;
    }

    struct task *first = NULL;
    bool after_current = scheduler_module.current_pid == 0;
    tasks_iterator iterator = tasks_begin(&scheduler_module.tasks);
    struct task *task;
    while (tasks_next(&scheduler_module.tasks, &iterator, NULL, &task)) {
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
        LOG(INFO, "Scheduler module starting task: pid=%llu", (unsigned long long)next->pid);
    }
    *args->next_frame = task_prepare_restore(next);
}


static bool scheduler_module_valid_output(const uint64_t pid) {
    if (pid == 0) {
        return true;
    }
    const struct task *target = tasks_get_ptr(&scheduler_module.tasks, &pid);
    return target != NULL && !task_state_is_finished(target->state) && port_registry_has_port(pid);
}


static void* scheduler_module_elf_allocate(const uint64_t size) {
    return heap_module_allocate(size);
}
static void scheduler_module_elf_free(void *memory, const uint64_t size) {
    heap_module_free(memory);
}


struct task* scheduler_module_current_task() {
    if (scheduler_module.current_pid == 0) {
        return NULL;
    }
    return tasks_get_ptr(&scheduler_module.tasks, &scheduler_module.current_pid);
}
struct task *scheduler_module_get_task(const uint64_t pid) {
    return tasks_get_ptr(&scheduler_module.tasks, &pid);
}
bool scheduler_module_push_input(const uint64_t pid, const input_event *e) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == NULL || task_state_is_finished(task->state) || e == NULL) {
        return false;
    }
    const file_handle file = task_files_get_file(&task->files, FD_INPUT);
    if (file == FILE_HANDLE_INVALID) {
        return false;
    }

    const int64_t written = disk_module_file_write(file, sizeof(*e), e);
    if (written == sizeof(*e)) {
        return true;
    }
    if (written != 0) {
        return false;
    }

    const input_event overflow = {.type = input_event_type_overflow};
    if (disk_module_file_write(file, sizeof(overflow), &overflow) != sizeof(overflow)) {
        return false;
    }
    return disk_module_file_write(file, sizeof(*e), e) == sizeof(*e);
}
bool scheduler_module_push_file_offer(const uint64_t pid, const file_offer_inbox_entry *entry) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == NULL || task_state_is_finished(task->state) || entry == NULL) {
        return false;
    }
    const file_handle file = task_files_get_file(&task->files, FD_FILE_OFFER_INBOX);
    return file != FILE_HANDLE_INVALID && disk_module_file_write(file, sizeof(*entry), entry) == sizeof(*entry);
}


bool scheduler_module_file_share(const uint64_t target_pid, const uint64_t count, const uint64_t *fds) {
    struct task *source = scheduler_module_current_task();
    struct task *target = scheduler_module_get_task(target_pid);
    if (source == NULL || target == NULL || task_state_is_finished(source->state) || task_state_is_finished(target->state)) {
        return false;
    }

    file_offer_inbox_entry entry;
    if (!task_files_create_offer(&source->files, source->pid, target_pid, count, fds, &entry)) {
        return false;
    }
    if (!scheduler_module_push_file_offer(target_pid, &entry)) {
        task_files_remove_offer(&source->files, entry.offer_id);
        return false;
    }
    return true;
}
bool scheduler_module_file_share_accept(const uint64_t source_pid, const uint64_t offer_id, const uint64_t count, uint64_t *fds) {
    struct task *source = scheduler_module_get_task(source_pid);
    struct task *target = scheduler_module_current_task();
    if (source == NULL || task_state_is_finished(source->state) || target == NULL || fds == NULL) {
        return false;
    }
    const file_offer *offer = task_files_get_offer(&source->files, offer_id);
    if (offer == NULL || offer->target_pid != target->pid || offer->count != count) {
        return false;
    }

    uint64_t installed_fds[FILE_SHARE_MAX_FILES];
    for (uint64_t i = 0; i < count; i++) {
        installed_fds[i] = task_files_install_first_free(&target->files, offer->files[i]);
        if (installed_fds[i] == FD_INVALID) {
            for (uint64_t j = 0; j < i; j++) {
                task_files_close(&target->files, installed_fds[j]);
            }
            return false;
        }
    }
    if (!task_files_remove_offer(&source->files, offer_id)) {
        for (uint64_t i = 0; i < count; i++) {
            task_files_close(&target->files, installed_fds[i]);
        }
        return false;
    }
    memcpy(fds, installed_fds, count * sizeof(uint64_t));
    return true;
}
bool scheduler_module_file_share_reject(const uint64_t source_pid, const uint64_t offer_id) {
    struct task *source = scheduler_module_get_task(source_pid);
    struct task *target = scheduler_module_current_task();
    if (source == NULL || target == NULL) {
        return false;
    }
    const file_offer *offer = task_files_get_offer(&source->files, offer_id);
    return offer != NULL && offer->target_pid == target->pid && task_files_remove_offer(&source->files, offer_id);
}

child_exit_result scheduler_module_take_any_child_exit(child_exit *exit) {
    if (exit == NULL) {
        return child_exit_no_child;
    }
    struct task *parent = scheduler_module_current_task();
    if (parent == NULL) {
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
    if (pid == 0 || exit == NULL) {
        return child_exit_no_child;
    }
    struct task *parent = scheduler_module_current_task();
    if (parent == NULL) {
        return child_exit_no_child;
    }

    child_record *record = child_records_get_ptr(&parent->children, &pid);
    if (record == NULL) {
        return child_exit_no_child;
    }
    if (!record->finished) {
        return child_exit_not_ready;
    }

    *exit = (child_exit){.pid = pid, .exit_code = record->exit_code};
    child_records_remove(&parent->children, &pid);
    return child_exit_taken;
}
bool scheduler_module_task_is_alive(const uint64_t pid) {
    const struct task *task = tasks_get_ptr(&scheduler_module.tasks, &pid);
    return task && !task_state_is_finished(task->state);
}


api *scheduler_module_get_api() {
    return &scheduler_module.api;
}
static API void scheduler_module_api_undefined_function() {
    PANIC(scheduler_module_vtable.base.name, "Function not defined");
}
void scheduler_module_api_reset(api *table) {
    void **entries = (void**)table;
    void *handler = (void*)scheduler_module_api_undefined_function;
    for (uint64_t i = 0; i < sizeof(api) / sizeof(void*); i++) {
        entries[i] = handler;
    }
}
