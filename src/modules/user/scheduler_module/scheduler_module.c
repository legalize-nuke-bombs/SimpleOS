//
// Created by nikita on 18.12.2026.
//

#include "scheduler_module.h"

#include "../../../kernel.h"
#include "../timer_module/timer_module.h"
#include "../memory_module/memory_module.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/panic_module/panic_module.h"


#define SCHEDULER_MODULE_TASKS_NUM 16


enum task_state {
    task_state_empty,
    task_state_ready,
    task_state_running,
};

typedef void (*task_entry_t)(const struct task_start_args *args) __attribute__((sysv_abi));

struct task {
    enum task_state state;
    uint64_t pid;
    task_entry_t entry;
    void *image;
    uint64_t image_pages;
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
    if (!memory_module_free_pages(task->image, task->image_pages)) {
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
        LOG(INFO, "Scheduler module starting task: pid=%llu entry=%p", task->pid, task->entry);
        task->entry(&task->start_args);

        const uint64_t pid = task->pid;
        scheduler_module_release_task(task);
        LOG(INFO, "Scheduler module finished task: pid=%llu", pid);
        return;
    }
}


bool scheduler_module_register_task(void *entry, void *image, const uint64_t image_pages, const api *api) {
    if (entry == NULL || image == NULL || image_pages == 0 || api == NULL) {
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
            .entry = (task_entry_t)entry,
            .image = image,
            .image_pages = image_pages,
            .start_args = {
                .api = api,
                .pid = pid,
            },
        };
        scheduler_module.tasks_counter++;
        LOG(INFO, "Scheduler module registered task: pid=%llu pages=%llu", pid, image_pages);
        return true;
    }
    return false;
}
