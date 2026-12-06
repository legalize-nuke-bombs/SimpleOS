//
// Created by nikita on 06.12.2026.
//

#include "module_manager.h"

#include "module.h"
#include "../lib/types.h"
#include "custom/efi_printer_module.h"


#define MAX_MODULE_NUM 128


static struct module_manager {
    struct module* modules[MAX_MODULE_NUM];
    uint16_t modules_count;
} module_manager;


static bool module_manager_try_capture(struct module* module);



void module_manager_create() {
    module_manager_try_capture(module_create((struct module*)&efi_printer_module, &efi_printer_module_vtable));
}
void module_manager_destroy() {
    for (int32_t i = module_manager.modules_count - 1; i >= 0; i--) {
        const struct module* module = module_manager.modules[i];
        module_destroy(module);
    }
    module_manager.modules_count = 0;
}






static bool module_manager_try_capture(struct module* module) {
    if (module_manager.modules_count >= MAX_MODULE_NUM) {
        module_destroy(module);
        return false;
    }
    module_manager.modules[module_manager.modules_count] = module;
    module_manager.modules_count++;
    return true;
}