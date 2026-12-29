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
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <kernel/page_size.h>
#include <kernel/api.h>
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
    tasks_tombstones tasks_tombstones;
    struct task_shared_resources shared_resources;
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
static void scheduler_module_reap_done();
static struct task *scheduler_module_find_next();
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args);


static void scheduler_module_on_create() {
    scheduler_module_api_reset(&scheduler_module.api);
    task_shared_resources_create(&scheduler_module.shared_resources);
    tasks_create(&scheduler_module.tasks);
    tasks_tombstones_create(&scheduler_module.tasks_tombstones);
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
        task_shared_resources_release_all(&scheduler_module.shared_resources, task->pid);
        task_destroy_full(task);
    }
    tasks_destroy(&scheduler_module.tasks);

    tasks_tombstones_iterator tombstones_iterator = tasks_tombstones_begin(&scheduler_module.tasks_tombstones);
    struct task_tombstone *tombstone;
    while (tasks_tombstones_next(&scheduler_module.tasks_tombstones, &tombstones_iterator, NULL, &tombstone)) {
        if (tombstone->name) {
            heap_module_free(tombstone->name);
        }
    }
    tasks_tombstones_destroy(&scheduler_module.tasks_tombstones);
    task_shared_resources_destroy(&scheduler_module.shared_resources);
}


task_execute_result scheduler_module_register_task(const char *name, const void *data, const uint64_t size, const file_handle stdout, const file_handle stderr, const bool block_untrusted, const uint64_t user_args_num, const char **user_args) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t pid = scheduler_module.tasks_counter + 1;
    task_execute_result result = {.ok = true, .pid = pid};
    struct elf_image image = {0};
    LOG(INFO, "Scheduler module is trying to register task name=%s pid=%llu...", name, (unsigned long long)pid);

    const char *trusted_name = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && trusted_name == NULL) {
        LOG(INFO, "Schedule module blocked untrusted task %s", name);
        result.ok = false;
        result.error = task_execute_error_untrusted;
        goto done;
    }

    const struct elf_allocator allocator = {
        .allocate = scheduler_module_elf_allocate,
        .free = scheduler_module_elf_free,
    };
    const enum elf_status status = elf_image_create(&image, data, size, MEMORY_PAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        LOG(status == elf_status_memory_error ? WARN : INFO, "Schedule module failed to create elf_image for task %s status=%u", name, (uint32_t)status);
        result.ok = false;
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

    if (!tasks_try_add(&scheduler_module.tasks, &pid, (struct task){0})) {
        LOG(WARN, "Scheduler module failed to register task %s: out of memory", name);
        result.ok = false;
        result.error = task_execute_error_memory_error;
        goto done;
    }

    struct task *task = tasks_get_ptr(&scheduler_module.tasks, &pid);
    if (!task_create(task, pid, name, &image, trusted_name, stdout, stderr, &scheduler_module.api, user_args_num, user_args)) {
        LOG(WARN, "Scheduler module failed to create task %s: out of memory", name);
        tasks_remove(&scheduler_module.tasks, &pid);
        result.ok = false;
        result.error = task_execute_error_memory_error;
        goto done;
    }

    LOG(INFO, "Scheduler module registered task name=%s pid=%llu trusted=%s", name, (unsigned long long)pid, trusted_name != NULL ? trusted_name : "untrusted");
    scheduler_module.tasks_counter++;

done:
    elf_image_destroy(&image);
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
    tasks_iterator iterator = tasks_begin(&scheduler_module.tasks);
    struct task *task;
    while (tasks_next(&scheduler_module.tasks, &iterator, NULL, &task)) {
        if (task->state != task_state_done || task->pid == scheduler_module.current_pid) {
            continue;
        }

        const uint64_t task_pid = task->pid;
        const int64_t task_exit_code = task->exit_code;
        if (!tasks_tombstones_try_add(&scheduler_module.tasks_tombstones, &task_pid, (struct task_tombstone){0})) {
            LOG(WARN, "Scheduler module failed to tombstone task pid=%llu: out of memory", (unsigned long long)task_pid);
            continue;
        }

        struct task_tombstone *tombstone = tasks_tombstones_get_ptr(&scheduler_module.tasks_tombstones, &task_pid);
        // TODO: Remove file offers targeting task_pid from other tasks.
        task_shared_resources_release_all(&scheduler_module.shared_resources, task_pid);
        task_destroy_tombstone(task, tombstone);
        tasks_remove(&scheduler_module.tasks, &task_pid);
        LOG(INFO, "Scheduler module finished task pid=%llu with exit code %lld", (unsigned long long)task_pid, (long long)task_exit_code);
    }
}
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
bool scheduler_module_push_unreliable_event(const uint64_t pid, const event_unreliable *e) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == NULL || task->state == task_state_done || e == NULL) {
        return false;
    }
    const file_handle file = task_files_get_file(&task->files, FD_EVENT_UNRELIABLE);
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

    const event_unreliable overflow = {.type = event_unreliable_type_overflow};
    if (disk_module_file_write(file, sizeof(overflow), &overflow) != sizeof(overflow)) {
        return false;
    }
    return disk_module_file_write(file, sizeof(*e), e) == sizeof(*e);
}
bool scheduler_module_push_reliable_event(const uint64_t pid, const event_reliable *e) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == NULL || task->state == task_state_done || e == NULL) {
        return false;
    }
    const file_handle file = task_files_get_file(&task->files, FD_EVENT_RELIABLE);
    return file != FILE_HANDLE_INVALID && disk_module_file_write(file, sizeof(*e), e) == sizeof(*e);
}


bool scheduler_module_file_share(const uint64_t target_pid, const uint64_t count, const uint64_t *fds) {
    struct task *source = scheduler_module_current_task();
    struct task *target = scheduler_module_get_task(target_pid);
    if (source == NULL || target == NULL || source->state == task_state_done || target->state == task_state_done) {
        return false;
    }

    event_reliable e = {.type = event_reliable_type_files_shared};
    if (!task_files_create_offer(&source->files, source->pid, target_pid, count, fds, &e.files_shared)) {
        return false;
    }
    if (!scheduler_module_push_reliable_event(target_pid, &e)) {
        task_files_remove_offer(&source->files, e.files_shared.offer_id);
        return false;
    }
    return true;
}
bool scheduler_module_file_share_accept(const uint64_t source_pid, const uint64_t offer_id, const uint64_t count, uint64_t *fds) {
    struct task *source = scheduler_module_get_task(source_pid);
    struct task *target = scheduler_module_current_task();
    if (source == NULL || source->state == task_state_done || target == NULL || fds == NULL) {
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

bool scheduler_module_get_task_representation(const uint64_t pid, task_representation *representation) {
    const struct task *task = tasks_get_ptr(&scheduler_module.tasks, &pid);
    if (task != NULL) {
        *representation = task_get_representation(task);
        return true;
    }

    const struct task_tombstone *tombstone = tasks_tombstones_get_ptr(&scheduler_module.tasks_tombstones, &pid);
    if (tombstone == NULL) {
        return false;
    }
    *representation = task_tombstone_get_representation(tombstone);
    return true;
}
struct task_shared_resources *scheduler_module_get_shared_resources() {
    return &scheduler_module.shared_resources;
}
tasks *scheduler_module_get_tasks() {
    return &scheduler_module.tasks;
}
tasks_tombstones *scheduler_module_get_tasks_tombstones() {
    return &scheduler_module.tasks_tombstones;
}
uint64_t scheduler_module_get_tasks_lifetime_count() {
    return scheduler_module.tasks_counter;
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
