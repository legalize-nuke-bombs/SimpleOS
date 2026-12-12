//
// Created by nikita on 06.12.2026.
//

#include "module_manager.h"
#include "module.h"
#include "../lib/types.h"
#include "custom/console_module/console_module.h"
#include "custom/filesystem_module/filesystem_module.h"
#include "custom/graphics_module/graphics_module.h"
#include "custom/keyboard_module/keyboard_module.h"
#include "custom/logger_module/logger_module.h"
#include "custom/random_module/random_module.h"
#include "custom/console_tab_switcher_module/console_tab_switcher_module.h"
#include "custom/interruption_handler_module/interruption_handler_module.h"
#include "custom/memory_module/memory_module.h"
#include "custom/panic_module/panic_module.h"
#include "custom/pic_module/pic_module.h"
#include "custom/power_module/power_module.h"
#include "custom/timer_module/timer_module.h"


#define MAX_MODULE_NUM 256


static struct module_manager {
    struct module* modules[MAX_MODULE_NUM];
    uint16_t modules_count;
} module_manager;


static void module_manager_report_module_progress(const char *module_name, const char *verb);
static bool module_manager_try_register(void *module, const struct module_vtable *module_vtable);



void module_manager_create() {
    LOG(INFO, "Module manager is creating...");
    module_manager_try_register(&memory_module, &memory_module_vtable);
    module_manager_try_register(&graphics_module, &graphics_module_vtable);
    module_manager_try_register(&console_module, &console_module_vtable);
    module_manager_try_register(&console_tab_switcher_module, &console_tab_switcher_module_vtable);
    module_manager_try_register(&logger_module, &logger_module_vtable);
    module_manager_try_register(&panic_module, &panic_module_vtable);
    module_manager_try_register(&interruption_handler_module, &interruption_handler_module_vtable);
    module_manager_try_register(&pic_module, &pic_module_vtable);
    module_manager_try_register(&timer_module, &timer_module_vtable);
    module_manager_try_register(&random_module, &random_module_vtable);
    module_manager_try_register(&keyboard_module, &keyboard_module_vtable);
    module_manager_try_register(&power_module, &power_module_vtable);
    module_manager_try_register(&filesystem_module, &filesystem_module_vtable);
}
void module_manager_destroy() {
    LOG(INFO, "Module manager is destroying...");
    for (int32_t i = module_manager.modules_count - 1; i >= 0; i--) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "destroying");
        module_destroy(module);
    }
    module_manager.modules_count = 0;
}





static bool module_manager_try_register(void *module, const struct module_vtable *module_vtable) {
    if (module_manager.modules_count >= MAX_MODULE_NUM) {
        return false;
    }
    module_manager_report_module_progress(module_vtable->name, "creating");
    module_create(module, module_vtable);
    module_manager.modules[module_manager.modules_count] = module;
    module_manager.modules_count++;
    return true;
}

void module_manager_start() {
    LOG(INFO, "Module manager is starting...");
    for (uint16_t i = 0; i < module_manager.modules_count; i++) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "starting");
        module_start(module);
    }
}
void module_manager_stop() {
    LOG(INFO, "Module manager is stopping...");
    for (int32_t i = module_manager.modules_count - 1; i >= 0; i--) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "stopping");
        module_stop(module);
    }
}




static void module_manager_report_module_progress(const char *module_name, const char *verb) {
    LOG(INFO, "Module `%s` is %s...", module_name, verb);
}