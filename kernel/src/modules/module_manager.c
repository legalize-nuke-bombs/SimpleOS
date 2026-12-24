//
// Created by nikita on 06.12.2026.
//

#include "module_manager.h"
#include "module.h"
#include "core_module.h"
#include "user_module.h"
#include <shared/types.h>
#include <shared/tsort.h>
#include "modules/core/interruption_handler_module/interruption_handler_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "modules/core/display_module/display_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/keyboard_module/keyboard_module.h"
#include "modules/user/random_module/random_module.h"
#include "modules/user/display_tab_switcher_module/display_tab_switcher_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_api_module/scheduler_api_module.h"
#include "modules/user/scheduler_events_module/scheduler_events_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/integrity_module/integrity_module.h"
#include "modules/user/pic_module/pic_module.h"
#include "modules/user/power_module/power_module.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/user/clock_smart_module/clock_smart_module.h"
#include "modules/user/usermode_helper_module/usermode_helper_module.h"
#include "user/config_module/config_module.h"


#define MAX_CORE_MODULES_NUM 16
#define MAX_USER_MODULES_NUM 128


static struct module_manager {
    const char* name;

    struct core_module* core_modules[MAX_CORE_MODULES_NUM];
    uint32_t core_modules_count;

    struct user_module* user_modules[MAX_USER_MODULES_NUM];
    uint32_t user_modules_count;
} module_manager;



static void module_manager_register_core();
static void module_manager_register_user();
static void module_manager_resolve_dependencies(struct module **modules, uint32_t modules_count);
static void module_manager_create_modules(struct module * const *modules, uint32_t modules_count);
static void module_manager_destroy_modules(struct module * const *modules, uint32_t modules_count);

static uint32_t module_manager_dependencies_count(const struct module *module);
static struct module* module_manager_dependency(const struct module *module, uint32_t index);
static bool module_manager_equals(const struct module *a, const struct module *b);
TSORT_DEFINE(module_topology, struct module, module_manager_dependencies_count, module_manager_dependency, module_manager_equals);




void module_manager_create() {
    LOG(INFO, "Module manager is creating...");
    module_manager.name = "Module manager";
    module_manager_register_core();
    module_manager_resolve_dependencies((struct module**)module_manager.core_modules, module_manager.core_modules_count);
    module_manager_create_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);
}
void module_manager_destroy() {
    LOG(INFO, "Module manager is destroying...");
    module_manager_destroy_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);
}




void module_manager_start() {
    LOG(INFO, "Module manager is starting...");
    module_manager_register_user();
    module_manager_resolve_dependencies((struct module**)module_manager.user_modules, module_manager.user_modules_count);
    module_manager_create_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);
}
void module_manager_stop() {
    LOG(INFO, "Module manager is stopping...");
    module_manager_destroy_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);
}




static void module_manager_reg_core(void *module, const struct core_module_vtable *module_vtable) {
    if (module_manager.core_modules_count >= MAX_CORE_MODULES_NUM) {
        PANIC(module_manager.name, "Too many core modules");
        return;
    }
    ((struct core_module*)module)->base.vtable = (const struct module_vtable*)module_vtable;
    module_manager.core_modules[module_manager.core_modules_count++] = module;
}
static void module_manager_reg_user(void *module, const struct user_module_vtable *module_vtable) {
    if (module_manager.user_modules_count >= MAX_USER_MODULES_NUM) {
        PANIC(module_manager.name, "Too many user modules");
        return;
    }
     ((struct user_module*)module)->base.vtable = (const struct module_vtable*)module_vtable;
    module_manager.user_modules[module_manager.user_modules_count++] = module;
}
static void module_manager_register_core() {
    LOG(INFO, "Module manager is registering core modules...");
    module_manager_reg_core(&interruption_handler_module, &interruption_handler_module_vtable);
    module_manager_reg_core(&graphics_module, &graphics_module_vtable);
    module_manager_reg_core(&display_module, &display_module_vtable);
    module_manager_reg_core(&clock_dumb_module, &clock_dumb_module_vtable);
    module_manager_reg_core(&logger_module, &logger_module_vtable);
    module_manager_reg_core(&panic_module, &panic_module_vtable);
}
static void module_manager_register_user() {
    LOG(INFO, "Module manager is registering user modules...");
    module_manager_reg_user(&memory_module, &memory_module_vtable);
    module_manager_reg_user(&heap_module, &heap_module_vtable);
    module_manager_reg_user(&pic_module, &pic_module_vtable);
    module_manager_reg_user(&keyboard_module, &keyboard_module_vtable);
    module_manager_reg_user(&timer_module, &timer_module_vtable);
    module_manager_reg_user(&clock_smart_module, &clock_smart_module_vtable);
    module_manager_reg_user(&display_tab_switcher_module, &display_tab_switcher_module_vtable);
    module_manager_reg_user(&power_module, &power_module_vtable);
    module_manager_reg_user(&random_module, &random_module_vtable);
    module_manager_reg_user(&disk_module, &disk_module_vtable);
    module_manager_reg_user(&integrity_module, &integrity_module_vtable);
    module_manager_reg_user(&scheduler_module, &scheduler_module_vtable);
    module_manager_reg_user(&scheduler_api_module, &scheduler_api_module_vtable);
    module_manager_reg_user(&scheduler_events_module, &scheduler_events_module_vtable);
    module_manager_reg_user(&usermode_helper_module, &usermode_helper_module_vtable);
    module_manager_reg_user(&config_module, &config_module_vtable);
}



static void module_manager_resolve_dependencies(struct module **modules, const uint32_t modules_count) {
    LOG(INFO, "Module manager is resolving dependencies...");
    switch (module_topology_sort(modules, modules_count)) {
        case tsort_status_ok:
            return;
        case tsort_status_self_dependency:
            PANIC(module_manager.name, "Module self dependency")
        case tsort_status_unknown_dependency:
            PANIC(module_manager.name, "Module unknown dependency")
        case tsort_status_cycle:
            PANIC(module_manager.name, "Module dependency cycle")
    }
}
static uint32_t module_manager_dependencies_count(const struct module *module) {
    return module->vtable->deps_count;
}
static struct module* module_manager_dependency(const struct module *module, const uint32_t index) {
    return (struct module*)module->vtable->deps[index];
}
static bool module_manager_equals(const struct module *a, const struct module *b) {
    return a == b;
}





static void module_manager_create_modules(struct module * const *modules, const uint32_t modules_count) {
    LOG(INFO, "Module manager is creating modules...");
    for (uint32_t i = 0; i < modules_count; i++) {
        struct module *module = modules[i];
        LOG(INFO, "Module `%s` is creating...", module->vtable->name);
        module_create(module, module->vtable);
    }
}
static void module_manager_destroy_modules(struct module * const *modules, const uint32_t modules_count) {
    LOG(INFO, "Module manager is destroying modules...");
    for (int64_t i = (int64_t)modules_count - 1; i >= 0; i--) {
        const struct module *module = modules[i];
        LOG(INFO, "Module `%s` is destroying...", module->vtable->name);
        module_destroy(module);
    }
}
