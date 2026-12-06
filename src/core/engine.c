//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_context.h"
#include "version.h"
#include "../modules/module_manager.h"
#include "../modules/custom/efi_printer_module.h"


static struct engine {
    struct engine_context *context;
} engine;


void engine_create(struct engine_context *context) {
    engine.context = context;
    module_manager_create();
}
void engine_destroy() {
    module_manager_destroy();
}

void engine_run() {
    efi_printer_module_clear();
    efi_printer_module_println("SimpleOS");
    efi_printer_module_println(VERSION_STR);
    efi_printer_module_println("Press any key to exit");
    efi_printer_module_flush();

    for (;;) {
        module_manager_tick();
    }
}


struct engine_context* engine_get_context() {
    return engine.context;
}