#include "scheduler_events_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_module/task_shared_resources.h"
#include "modules/user/keyboard_module/keyboard_module.h"
#include "modules/core/display_module/display_module.h"
#include "modules/core/panic_module/panic_module.h"
#include <shared/cpu.h>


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


static void scheduler_events_module_on_create() {
    if (!keyboard_module_key_event_subscribe(&scheduler_events_module, scheduler_events_module_handle_key_event)) {
        PANIC(scheduler_events_module_vtable.base.name, "Failed to subscribe to keyboard events");
    }
    if (!display_module_on_tab_switched_subscribe(&scheduler_events_module, scheduler_events_module_handle_tab_switched)) {
        PANIC(scheduler_events_module_vtable.base.name, "Failed to subscribe to tab switch events");
    }
}
static void scheduler_events_module_on_destroy() {
    display_module_on_tab_switched_unsubscribe(&scheduler_events_module);
    keyboard_module_key_event_unsubscribe(&scheduler_events_module);
}


static void scheduler_events_module_handle_key_event(void *listener, void *context) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();

    const struct keyboard_key_event_callback_args *args = context;
    const event_unreliable e = {
        .type = event_unreliable_type_key,
        .key = {
            .code = args->code,
            .key = args->key,
            .down = args->down,
            .repeat = args->repeat,
        }
    };
    const struct task_shared_resources *shared_resources = scheduler_module_get_shared_resources();
    const uint64_t pid = task_shared_resources_get_tab_owner(shared_resources, display_module_get_tab());
    if (pid) {
        scheduler_module_push_unreliable_event(pid, &e);
    }

    cpu_interrupts_restore(interrupt_flags);
}
static void scheduler_events_module_handle_tab_switched(void *listener, void *context) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();

    const struct display_on_tab_switched_callback_args *args = context;
    const struct task_shared_resources *shared_resources = scheduler_module_get_shared_resources();
    const uint64_t old_owner = task_shared_resources_get_tab_owner(shared_resources, args->old_tab);
    const uint64_t new_owner = task_shared_resources_get_tab_owner(shared_resources, args->new_tab);

    if (old_owner && old_owner != new_owner) {
        const event_unreliable e = {
            .type = event_unreliable_type_tab_switched,
            .tab_switched = {.visible = false},
        };
        scheduler_module_push_unreliable_event(old_owner, &e);
    }
    if (new_owner) {
        const event_unreliable e = {
            .type = event_unreliable_type_tab_switched,
            .tab_switched = {.visible = true},
        };
        scheduler_module_push_unreliable_event(new_owner, &e);
    }

    cpu_interrupts_restore(interrupt_flags);
}
