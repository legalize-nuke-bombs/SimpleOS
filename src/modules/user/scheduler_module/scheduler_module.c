//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"

#include "../../../kernel.h"
#include "../timer_module/timer_module.h"
#include "../memory_module/memory_module.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/panic_module/panic_module.h"
#include "modules/core/api_module/api_module.h"


#define SCHEDULER_MODULE_TASKS_NUM 16


enum task_state {
    task_state_empty,
    task_state_ready,
    task_state_running,
};

struct task {
    enum task_state state;
    uint64_t pid;
    struct elf_image image;
    struct task_start_args start_args;
};


static void scheduler_module_on_create();
static void scheduler_module_on_destroy();
const struct user_module_vtable scheduler_module_vtable = {
    .base.name = "scheduler",
    .base.on_create = scheduler_module_on_create,
    .base.on_destroy = scheduler_module_on_destroy,
    MODULE_DEPS(&timer_module, &memory_module)
};
struct scheduler_module {
    struct user_module base;
    struct task tasks[SCHEDULER_MODULE_TASKS_NUM];
    uint64_t tasks_counter;
} scheduler_module;


static void scheduler_module_handle_tick(void *listener, void *context);
static void scheduler_module_release_task(struct task *task);


static void scheduler_module_on_create() {
    scheduler_module.tasks_counter = 0;
    timer_module_subscribe(&scheduler_module, scheduler_module_handle_tick);
}
static void scheduler_module_on_destroy() {
    timer_module_unsubscribe(&scheduler_module);
    for (uint64_t i = 0; i < SCHEDULER_MODULE_TASKS_NUM; i++) {
        if (scheduler_module.tasks[i].state != task_state_empty) {
            scheduler_module_release_task(&scheduler_module.tasks[i]);
        }
    }
}


static void scheduler_module_release_task(struct task *task) {
    if (!elf_image_destroy(&task->image)) {
        PANIC(scheduler_module_vtable.base.name, "Unable to release task image");
        return;
    }
    *task = (struct task){0};
}


static void scheduler_module_handle_tick(void *listener, void *context) {
    for (uint64_t i = 0; i < SCHEDULER_MODULE_TASKS_NUM; i++) {
        struct task *task = &scheduler_module.tasks[i];
        if (task->state != task_state_ready) {
            continue;
        }

        task->state = task_state_running;
        LOG(INFO, "Scheduler module starting task: pid=%llu", task->pid);
        elf_image_run(&task->image, &task->start_args);

        const uint64_t pid = task->pid;
        scheduler_module_release_task(task);
        LOG(INFO, "Scheduler module finished task: pid=%llu", pid);
        return;
    }
}


bool scheduler_module_register_task(const struct elf_image *image) {
    if (image == NULL || image->memory == NULL) {
        return false;
    }

    for (uint64_t i = 0; i < SCHEDULER_MODULE_TASKS_NUM; i++) {
        struct task *task = &scheduler_module.tasks[i];
        if (task->state != task_state_empty) {
            continue;
        }

        const uint64_t pid = scheduler_module.tasks_counter + 1;
        *task = (struct task){
            .state = task_state_ready,
            .pid = pid,
            .image = *image,
            .start_args = {
                .api = api_module_get_api(),
                .pid = pid,
            },
        };
        scheduler_module.tasks_counter++;
        LOG(INFO, "Scheduler module registered task: pid=%llu", pid);
        return true;
    }
    return false;
}
