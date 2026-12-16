//
// Created by nikita on 06.12.2026.
//

#include "module_manager.h"
#include "module.h"
#include "core_module.h"
#include "user_module.h"
#include "../lib/types.h"
#include "../lib/memory.h"
#include "core/api_module/api_module.h"
#include "core/interruption_handler_module/interruption_handler_module.h"
#include "core/graphics_module/graphics_module.h"
#include "core/console_module/console_module.h"
#include "core/logger_module/logger_module.h"
#include "core/panic_module/panic_module.h"
#include "user/filesystem_module/filesystem_module.h"
#include "user/keyboard_module/keyboard_module.h"
#include "user/random_module/random_module.h"
#include "user/console_tab_switcher_module/console_tab_switcher_module.h"
#include "user/elf_module/elf_module.h"
#include "user/gui_module/gui_module.h"
#include "user/hgraphics_module/hgraphics_module.h"
#include "user/memory_module/memory_module.h"
#include "user/pic_module/pic_module.h"
#include "user/power_module/power_module.h"
#include "user/timer_module/timer_module.h"
#include "user/usermode_helper_module/usermode_helper_module.h"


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
static void module_manager_resolve_dependencies(struct module **modules, uint32_t modules_count, uint32_t max_modules_num);
static void module_manager_create_modules(struct module * const *modules, uint32_t modules_count);
static void module_manager_destroy_modules(struct module * const *modules, uint32_t modules_count);

static void module_manager_start_modules(struct module * const *modules, uint32_t modules_count);
static void module_manager_stop_modules(struct module * const *modules, uint32_t modules_count);




void module_manager_create() {
    LOG(INFO, "Module manager is creating...");
    module_manager.name = "Module manager";
    module_manager_register_core();
    module_manager_resolve_dependencies((struct module**)module_manager.core_modules, module_manager.core_modules_count, MAX_CORE_MODULES_NUM);
    module_manager_create_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);
}
void module_manager_destroy() {
    LOG(INFO, "Module manager is destroying...");
    module_manager_destroy_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);
}




void module_manager_start() {
    LOG(INFO, "Module manager is starting...");

    module_manager_start_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);

    module_manager_register_user();
    module_manager_resolve_dependencies((struct module**)module_manager.user_modules, module_manager.user_modules_count, MAX_USER_MODULES_NUM);
    module_manager_create_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);

    cpu_sti();
    module_manager_start_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);
}
void module_manager_stop() {
    LOG(INFO, "Module manager is stopping...");
    module_manager_stop_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);
    cpu_cli();

    module_manager_destroy_modules((struct module**)module_manager.user_modules, module_manager.user_modules_count);
    module_manager_stop_modules((struct module**)module_manager.core_modules, module_manager.core_modules_count);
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
    module_manager_reg_core(&api_module, &api_module_vtable);
    module_manager_reg_core(&interruption_handler_module, &interruption_handler_module_vtable);
    module_manager_reg_core(&graphics_module, &graphics_module_vtable);
    module_manager_reg_core(&console_module, &console_module_vtable);
    module_manager_reg_core(&logger_module, &logger_module_vtable);
    module_manager_reg_core(&panic_module, &panic_module_vtable);
}
static void module_manager_register_user() {
    LOG(INFO, "Module manager is registering user modules...");
    module_manager_reg_user(&gui_module, &gui_module_vtable);
    module_manager_reg_user(&memory_module, &memory_module_vtable);
    module_manager_reg_user(&pic_module, &pic_module_vtable);
    module_manager_reg_user(&keyboard_module, &keyboard_module_vtable);
    module_manager_reg_user(&timer_module, &timer_module_vtable);
    module_manager_reg_user(&console_tab_switcher_module, &console_tab_switcher_module_vtable);
    module_manager_reg_user(&power_module, &power_module_vtable);
    module_manager_reg_user(&random_module, &random_module_vtable);
    module_manager_reg_user(&filesystem_module, &filesystem_module_vtable);
    module_manager_reg_user(&hgraphics_module, &hgraphics_module_vtable);
    module_manager_reg_user(&elf_module, &elf_module_vtable);
    module_manager_reg_user(&usermode_helper_module, &usermode_helper_module_vtable);
}



static bool module_manager_module_exists(struct module * const *modules, const uint32_t modules_count, const struct module *module) {
    for (uint32_t i = 0; i < modules_count; i++) {
        if (modules[i] == module) {
            return true;
        }
    }
    return false;
}
static void module_manager_resolve_dependencies(struct module **modules, const uint32_t modules_count, const uint32_t max_modules_num) {
    LOG(INFO, "Module manager is resolving dependencies...");
    uint32_t in_degree[max_modules_num];
    memset(in_degree, 0, sizeof(in_degree));
    uint32_t queue[max_modules_num];
    uint32_t head = 0;
    uint32_t tail = 0;

    struct module* sorted[max_modules_num];
    uint32_t sorted_count = 0;

    for (uint32_t i = 0; i < modules_count; i++) {
        const struct module_vtable *vtable = modules[i]->vtable;
        in_degree[i] = vtable->deps_count;

        for (uint32_t d = 0; d < vtable->deps_count; d++) {
            if (vtable->deps[d] == modules[i]) {
                PANIC(module_manager.name, "Module self dependency")
                return;
            }
            if (!module_manager_module_exists(modules, modules_count, vtable->deps[d])) {
                PANIC(module_manager.name, "Module unknown dependency")
                return;
            }
        }

        if (in_degree[i] == 0) {
            queue[tail++] = i;
        }
    }

    while (head < tail) {
        const uint32_t current = queue[head++];
        sorted[sorted_count++] = modules[current];

        for (uint32_t i = 0; i < modules_count; i++) {
            if (in_degree[i] == 0) {
                continue;
            }

            const struct module_vtable *vtable = modules[i]->vtable;
            for (uint32_t d = 0; d < vtable->deps_count; d++) {
                if (vtable->deps[d] == modules[current]) {
                    if (--in_degree[i] == 0) {
                        queue[tail++] = i;
                    }
                }
            }
        }
    }

    if (sorted_count != modules_count) {
        PANIC(module_manager.name, "Module dependency cycle")
        return;
    }

    memcpy(modules, sorted, sizeof(struct module*) * modules_count);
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

static void module_manager_start_modules(struct module * const *modules, const uint32_t modules_count) {
    LOG(INFO, "Module manager is starting modules...");
    for (uint32_t i = 0; i < modules_count; i++) {
        const struct module *module = modules[i];
        LOG(INFO, "Module `%s` is starting...", module->vtable->name);
        module_start(module);
    }
}
static void module_manager_stop_modules(struct module * const *modules, const uint32_t modules_count) {
    LOG(INFO, "Module manager is stopping modules...");
    for (int64_t i = (int64_t)modules_count - 1; i >= 0; i--) {
        const struct module *module = modules[i];
        LOG(INFO, "Module `%s` is stopping...", module->vtable->name);
        module_stop(module);
    }
}
