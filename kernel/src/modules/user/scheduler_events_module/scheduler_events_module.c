#include "scheduler_events_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_module/task.h"
#include "modules/user/scheduler_module/task_shared_resources.h"
#include "modules/user/keyboard_module/keyboard_module.h"
#include "modules/core/display_module/display_module.h"
#include "modules/user/disk_module/disk_module.h"
#include <shared/cpu.h>
#include "modules/user/scheduler_module/events/event.h"


static void scheduler_events_module_on_create();
static void scheduler_events_module_on_destroy();
const struct user_module_vtable scheduler_events_module_vtable = {
    .base.name = "scheduler_events",
    .base.on_create = scheduler_events_module_on_create,
    .base.on_destroy = scheduler_events_module_on_destroy,
    MODULE_DEPS(&scheduler_module, &keyboard_module)
};
struct scheduler_events_module {
    struct user_module base;
} scheduler_events_module;


static void scheduler_events_module_handle_key_event(void *listener, void *context);
static void scheduler_events_module_handle_tab_switched(void *listener, void *context);
static bool scheduler_events_module_push_event(uint64_t pid, const event *e);


static void scheduler_events_module_on_create() {
    keyboard_module_key_event_subscribe(&scheduler_events_module, scheduler_events_module_handle_key_event);
    display_module_on_tab_switched_subscribe(&scheduler_events_module, scheduler_events_module_handle_tab_switched);
}
static void scheduler_events_module_on_destroy() {
    display_module_on_tab_switched_unsubscribe(&scheduler_events_module);
    keyboard_module_key_event_unsubscribe(&scheduler_events_module);
}


static bool scheduler_events_module_push_event(const uint64_t pid, const event *e) {
    struct task *task = scheduler_module_get_task(pid);
    if (task == NULL) {
        return false;
    }
    const file_handle handle = task_resources_get_file_handle(&task->resources, FD_EVENT);
    return handle != FILE_HANDLE_INVALID && disk_module_file_write(handle, sizeof(*e), e) == sizeof(*e);
}
static void scheduler_events_module_handle_key_event(void *listener, void *context) {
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
    const struct task_shared_resources *shared_resources = scheduler_module_get_shared_resources();
    const uint64_t pid = shared_resources->tab_owners[display_module_get_tab()];
    scheduler_events_module_push_event(pid, &e);

    cpu_interrupts_restore(interrupt_flag);
}
static void scheduler_events_module_handle_tab_switched(void *listener, void *context) {
    const uint64_t interrupt_flag = cpu_interrupts_disable();

    const struct display_on_tab_switched_callback_args *args = context;
    const uint64_t old_tab = args->old_tab;
    const uint64_t new_tab = args->new_tab;
    const struct task_shared_resources *shared_resources = scheduler_module_get_shared_resources();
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
        scheduler_events_module_push_event(old_active_owner, &e);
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
        scheduler_events_module_push_event(new_active_owner, &e);
    }

    cpu_interrupts_restore(interrupt_flag);
}
