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

    const EFI_SYSTEM_TABLE *system_table = engine.context->system_table;
    UINTN event_index;
    EFI_INPUT_KEY key;
    system_table->BootServices->WaitForEvent(
        1,
        &system_table->ConIn->WaitForKey,
        &event_index
    );
    system_table->ConIn->ReadKeyStroke(system_table->ConIn, &key);
}


struct engine_context* engine_get_context() {
    return engine.context;
}