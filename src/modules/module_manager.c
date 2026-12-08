//
// Created by nikita on 06.12.2026.
//

#include "module_manager.h"

#include "module.h"
#include "../lib/types.h"
#include "custom/crush_handler/crush_handler_module.h"
#include "custom/console_module/console_module.h"
#include "custom/efi_printer_module.h"
#include "custom/filesystem_module.h"
#include "custom/graphics_module/graphics_module.h"
#include "custom/keyboard_module.h"
#include "custom/logger_module.h"
#include "custom/memory_module.h"
#include "custom/random_module.h"
#include "custom/vm_module/vm_module.h"


#define MAX_MODULE_NUM 256
#define MAX_TICKABLE_COUNT 128


static struct module_manager {
    struct module* modules[MAX_MODULE_NUM];
    uint16_t modules_count;

    struct module* tickable[MAX_MODULE_NUM];
    uint16_t tickable_count;
} module_manager;


static void module_manager_report_module_progress(const char *module_name, const char *verb);
static bool module_manager_try_register(void *module, const struct module_vtable *module_vtable);



void module_manager_create() {
    module_manager_try_register(&graphics_module, &graphics_module_vtable);
    module_manager_try_register(&crush_handler_module, &crush_handler_module_vtable);
    module_manager_try_register(&efi_printer_module, &efi_printer_module_vtable);
    module_manager_try_register(&logger_module, &logger_module_vtable);
    module_manager_try_register(&memory_module, &memory_module_vtable);
    module_manager_try_register(&random_module, &random_module_vtable);
    module_manager_try_register(&keyboard_module, &keyboard_module_vtable);
    module_manager_try_register(&filesystem_module, &filesystem_module_vtable);
    module_manager_try_register(&vm_module, &vm_module_vtable);
    module_manager_try_register(&console_module, &console_module_vtable);
}
void module_manager_destroy() {
    for (int32_t i = module_manager.modules_count - 1; i >= 0; i--) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "destroying");
        module_destroy(module);
    }
    module_manager.modules_count = 0;
    module_manager.tickable_count = 0;
}





static bool module_manager_try_register(void *module, const struct module_vtable *module_vtable) {
    if (module_manager.modules_count >= MAX_MODULE_NUM) {
        return false;
    }
    module_manager_report_module_progress(module_vtable->name, "creating");
    module_manager.modules[module_manager.modules_count] = module_create(module, module_vtable);
    module_manager.modules_count++;
    if (module_is_tickable(module) && module_manager.tickable_count < MAX_TICKABLE_COUNT) {
        module_manager.tickable[module_manager.tickable_count] = module;
        module_manager.tickable_count++;
    }
    return true;
}

void module_manager_start() {
    for (uint16_t i = 0; i < module_manager.modules_count; i++) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "starting");
        module_start(module);
    }
}
void module_manager_stop() {
    for (int32_t i = module_manager.modules_count - 1; i >= 0; i--) {
        struct module* module = module_manager.modules[i];
        module_manager_report_module_progress(module_get_name(module), "stopping");
        module_stop(module);
    }
}


void module_manager_tick() {
    for (uint16_t i = 0; i < module_manager.tickable_count; i++) {
        const struct module* module = module_manager.tickable[i];
        module_tick(module);
    }
}



static void module_manager_report_module_progress(const char *module_name, const char *verb) {
    logger_module_log("Module `");
    logger_module_log(module_name);
    logger_module_log("` is ");
    logger_module_log(verb);
    logger_module_log("...\n");
    logger_module_flush();
}