//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "task.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tlist.h>
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/core/api_module/api_module.h"
#include "modules/user/config_module/config_module.h"
#include "../memory_module/mpage.h"
#include <shared/cpu.h>


TLIST_DEFINE(tasks_list, struct task, MALLOC, FREE)


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module, &integrity_module, &config_module)
};
struct scheduler_module {
    struct user_module base;
    tasks_list tasks;
    uint64_t tasks_counter;
    uint64_t current_pid;
    void *idle_frame;
    bool block_untrusted;
} scheduler_module;


static void scheduler_module_set_api(bool state);
static void* scheduler_module_elf_allocate(uint64_t size);
static void scheduler_module_elf_free(void *memory, uint64_t size);
static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_save_current(void *interrupted_frame);
static void scheduler_module_reap_done();
static struct task *scheduler_module_find_next();
static void scheduler_module_resume_next(struct task *next, const struct timer_callback_args *args);


static void scheduler_module_on_create() {
    tasks_list_create(&scheduler_module.tasks);
    if (config_module_get_bool("block_untrusted", false, &scheduler_module.block_untrusted) != setting_status_ok) {
        LOG(WARN, "Scheduler module failed to get block_untrusted setting, fallback to %d", scheduler_module.block_untrusted);
    }
    LOG(INFO, "Scheduler module block_untrusted=%d", scheduler_module.block_untrusted);
    scheduler_module_set_api(true);
    timer_module_subscribe(&scheduler_module, scheduler_module_handle_tick);
}
static void scheduler_module_on_destroy() {
    timer_module_unsubscribe(&scheduler_module);
    scheduler_module_set_api(false);
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        task_destroy(task);
    }
    tasks_list_destroy(&scheduler_module.tasks);
}


void scheduler_module_register_task(const char *name, const void *data, const uint64_t size, const bool block_untrusted, const uint64_t args_num, const char **args) {
    const uint64_t interrupt_flags = cpu_interrupts_save();
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t pid = scheduler_module.tasks_counter + 1;
    LOG(INFO, "Scheduler module is trying to register task name=%s pid=%llu...", name, pid);

    const struct integrity_result integrity_result = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && !integrity_result.trusted) {
        LOG(INFO, "Schedule module blocked untrusted task %s", name);
        goto done;
    }

    const struct elf_allocator allocator = {
        .allocate = scheduler_module_elf_allocate,
        .free = scheduler_module_elf_free,
    };
    struct elf_image image;
    const enum elf_status status = elf_image_create(&image, data, size, MPAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        LOG(WARN, "Schedule module failed to create elf_image for task %s status=%llu", name, status);
        goto done;
    }

    if (!tasks_list_add(&scheduler_module.tasks, (struct task){0})) {
        LOG(WARN, "Scheduler module failed to register task %s: out of memory", name);
        elf_image_destroy(&image);
        goto done;
    }

    if (!task_create(tasks_list_back(&scheduler_module.tasks), pid, name, image, integrity_result, args_num, args)) {
        LOG(WARN, "Scheduler module failed to create task %s: out of memory", name);
        tasks_list_pop_back(&scheduler_module.tasks);
        elf_image_destroy(&image);
        goto done;
    }

    LOG(INFO, "Scheduler module registered task name=%s pid=%llu trusted=%s args_num=%llu", name, pid, integrity_result.trusted ? integrity_result.trusted_name : "untrusted", args_num);
    scheduler_module.tasks_counter++;

done:
    cpu_interrupts_restore(interrupt_flags);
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

    struct task *current = NULL;
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        if (task->pid == scheduler_module.current_pid) {
            current = task;
            break;
        }
    }
    if (current == NULL) {
        PANIC(scheduler_module_vtable.base.name, "Current task not found");
    }

    task_save_state(current, interrupted_frame);
    current->state = current->exit_code_passed ? task_state_done : task_state_interrupted;
}
static void scheduler_module_reap_done() {
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks);) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        if (task->state != task_state_done || task->pid == scheduler_module.current_pid) {
            i++;
            continue;
        }

        LOG(INFO, "Scheduler module finished task pid=%llu with exit code %llu", task->pid, task->exit_code);
        task_destroy(task);
        tasks_list_set(&scheduler_module.tasks, i, *tasks_list_back(&scheduler_module.tasks));
        tasks_list_pop_back(&scheduler_module.tasks);
    }
}
static struct task *scheduler_module_find_next() {
    uint64_t current_index = tasks_list_count(&scheduler_module.tasks);
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        if (tasks_list_get(&scheduler_module.tasks, i)->pid == scheduler_module.current_pid) {
            current_index = i;
            break;
        }
    }

    const uint64_t tasks_num = tasks_list_count(&scheduler_module.tasks);
    for (uint64_t offset = 0; offset < tasks_num; offset++) {
        const uint64_t index = current_index < tasks_num ? (current_index + 1 + offset) % tasks_num : offset;
        struct task *task = tasks_list_get(&scheduler_module.tasks, index);
        if (task->state == task_state_created || task->state == task_state_interrupted) {
            return task;
        }
    }
    return NULL;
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


static API void scheduler_module_api_exit(const uint64_t pid, const int64_t code) {
    const uint64_t interrupt_flags = cpu_interrupts_save();
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        if (task->pid != pid || task->exit_code_passed) {
            continue;
        }
        task->exit_code = code;
        task->exit_code_passed = true;
        break;
    }
    cpu_interrupts_restore(interrupt_flags);
}
static API void scheduler_module_api_execute(uint64_t pid, const char* name, const char* script, const uint64_t script_size, const bool block_untrusted, const uint64_t args_num, const char** args) {
    scheduler_module_register_task(name, script, script_size, block_untrusted, args_num, args);
}
static void scheduler_module_set_api(const bool state) {
    api *api = api_module_get_api();
    if (state) {
        api->exit = scheduler_module_api_exit;
        api->execute = scheduler_module_api_execute;
    }
    else {
        api->exit = NULL;
        api->execute = NULL;
    }
}
