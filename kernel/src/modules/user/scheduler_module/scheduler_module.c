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
#include "task_start_args.h"
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/core/api_module/api_module.h"
#include "modules/user/config_module/config_module.h"
#include "../memory_module/mpage.h"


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
    bool block_untrusted;
} scheduler_module;


static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_set_api(bool state);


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


static void scheduler_module_handle_tick(void *listener, void *context) {
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        if (task->state != task_state_ready) {
            continue;
        }

        task->state = task_state_running;
        LOG(INFO, "Scheduler module starting task: pid=%llu", task->pid);
        const struct task_start_args start_args = {
            .magick = TASK_START_ARGS_MAGIC,
            .version = TASK_START_ARGS_VERSION,
            .pid = task->pid,
            .api = api_module_get_api(),
            .args_num = task->args_num, .args = task->args,
        };
        elf_image_run(&task->image, &start_args);

        if (task->exit_code_passed) {
            LOG(INFO, "Scheduler module finished task pid=%llu with exit code %llu", task->pid, task->exit_code);
        }
        else {
            LOG(INFO, "Scheduler module finished task pid=%llu with no exit code passed", task->pid);
        }

        task_destroy(task);
        tasks_list_set(&scheduler_module.tasks, i, *tasks_list_back(&scheduler_module.tasks));
        tasks_list_pop_back(&scheduler_module.tasks);
        return;
    }
}


static bool scheduler_module_elf_free(void *memory, const uint64_t size) {
    heap_module_free(memory);
    return true;
}


void scheduler_module_register_task(const char *name, const void *data, const uint64_t size, const bool block_untrusted, const uint64_t args_num, const char **args) {
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t pid = scheduler_module.tasks_counter + 1;
    LOG(INFO, "Scheduler module is trying to register task name=%s pid=%llu...", name, pid);

    const struct integrity_result integrity_result = integrity_module_check(data, size);
    if ((scheduler_module.block_untrusted || block_untrusted) && !integrity_result.trusted) {
        LOG(INFO, "Schedule module blocked untrusted task %s", name);
        return;
    }

    const struct elf_allocator allocator = {
        .allocate = heap_module_allocate,
        .free = scheduler_module_elf_free,
    };
    struct elf_image image;
    const enum elf_status status = elf_image_create(&image, data, size, MPAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        LOG(WARN, "Schedule module failed to create elf_image for task %s status=%llu", name, status);
        return;
    }

    if (!tasks_list_add(&scheduler_module.tasks, (struct task){0})) {
        LOG(WARN, "Scheduler module failed to register task %s: out of memory", name);
        elf_image_destroy(&image);
        return;
    }

    if (!task_create(tasks_list_back(&scheduler_module.tasks), pid, name, image, integrity_result, args_num, args)) {
        LOG(WARN, "Scheduler module failed to create task %s: out of memory", name);
        tasks_list_pop_back(&scheduler_module.tasks);
        elf_image_destroy(&image);
        return;
    }

    LOG(INFO, "Scheduler module registered task name=%s pid=%llu trusted=%s args_num=%llu", name, pid, integrity_result.trusted ? integrity_result.trusted_name : "untrusted", args_num);
    scheduler_module.tasks_counter++;
}





static API void scheduler_module_api_exit(uint64_t pid, int64_t code) {
    for (uint64_t i = 0; i < tasks_list_count(&scheduler_module.tasks); i++) {
        struct task *task = tasks_list_get(&scheduler_module.tasks, i);
        if (task->pid != pid || task->exit_code_passed) {
            continue;
        }
        task->exit_code = code;
        task->exit_code_passed = true;
        return;
    }
}
static API void scheduler_module_api_start(uint64_t pid, const char* name, const char* script, uint64_t script_size, bool block_untrusted, const uint64_t args_num, const char** args) {
    scheduler_module_register_task(name, script, script_size, block_untrusted, args_num, args);
}
static void scheduler_module_set_api(const bool state) {
    api *api = api_module_get_api();
    if (state) {
        api->exit = scheduler_module_api_exit;
        api->start_task = scheduler_module_api_start;
    }
    else {
        api->exit = NULL;
        api->start_task = NULL;
    }
}