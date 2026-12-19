//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"
#include "../timer_module/timer_module.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/panic_module/panic_module.h"
#include "task.h"
#include "modules/user/heap_module/heap_module.h"
#include "../../../lib/tlist.h"
#include "task_start_args.h"
#include "modules/core/api_module/api_module.h"


TLIST_DEFINE(tasks_list, struct task, MALLOC, FREE)


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module)
};
struct scheduler_module {
    struct user_module base;
    tasks_list tasks;
    uint64_t tasks_counter;
} scheduler_module;


static void scheduler_module_handle_tick(void *listener, void *context);


static void scheduler_module_on_create() {
    tasks_list_create(&scheduler_module.tasks);
    timer_module_subscribe(&scheduler_module, scheduler_module_handle_tick);
}
static void scheduler_module_on_destroy() {
    timer_module_unsubscribe(&scheduler_module);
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

        const uint64_t pid = task->pid;
        task->state = task_state_running;
        LOG(INFO, "Scheduler module starting task: pid=%llu", pid);
        const struct task_start_args start_args = {
            .pid = pid,
            .api = api_module_get_api()
        };
        elf_image_run(&task->image, &start_args);

        task_destroy(task);
        tasks_list_set(&scheduler_module.tasks, i, *tasks_list_back(&scheduler_module.tasks));
        tasks_list_pop_back(&scheduler_module.tasks);
        LOG(INFO, "Scheduler module finished task: pid=%llu", pid);
        return;
    }
}


void scheduler_module_capture_task(struct elf_image image) {
    const uint64_t pid = scheduler_module.tasks_counter + 1;
    LOG(INFO, "Scheduler module is trying to register task pid=%llu...", pid);

    if (!tasks_list_add(&scheduler_module.tasks, (struct task){0})) {
        LOG(WARN, "Scheduler module failed to register new task: out of memory");
        elf_image_destroy(&image);
        return;
    }

    task_create(tasks_list_back(&scheduler_module.tasks), pid, image);
    scheduler_module.tasks_counter++;
}
