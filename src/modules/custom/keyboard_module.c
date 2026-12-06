//
// Created by nikita on 06.12.2026.
//

#include "keyboard_module.h"
#include "efi_printer_module.h"
#include "../../core/engine_context.h"
#include "../../core/engine.h"
#include "../../lib/saction.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
static void keyboard_module_on_tick();
const struct module_vtable keyboard_module_vtable = {
    .name = "keyboard_module",
    .on_create = keyboard_module_on_create,
    .on_destroy = keyboard_module_on_destroy,
    .on_tick = keyboard_module_on_tick
};


struct keyboard_module {
    struct module base;
    EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *input;
    bool ok;
    struct saction on_key_pressed;
} keyboard_module;


static void keyboard_module_on_create() {
    const struct engine_context *context = engine_get_context();
    const EFI_SYSTEM_TABLE *system_table = context->system_table;
    const EFI_BOOT_SERVICES *boot_services = system_table->BootServices;
    static EFI_GUID input_ex_guid = EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL_GUID;
    const EFI_STATUS status = boot_services->LocateProtocol(&input_ex_guid, NULL, (VOID**)&keyboard_module.input);
    if (EFI_ERROR(status)) {
        return;
    }
    keyboard_module.ok = true;
    keyboard_module.on_key_pressed = saction_create();
}
static void keyboard_module_on_destroy() {
    saction_destroy(&keyboard_module.on_key_pressed);
}

static void keyboard_module_on_tick() {
    if (!keyboard_module.ok || !saction_has_subscribers(&keyboard_module.on_key_pressed)) {
        return;
    }
    while (true) {
        struct keyboard_module_on_key_pressed_callback_data callback_data = {
            .key = {0}
        };
        const EFI_STATUS status = keyboard_module.input->ReadKeyStrokeEx(keyboard_module.input, &callback_data.key);
        if (EFI_ERROR(status)) {
            break;
        }
        saction_invoke(&keyboard_module.on_key_pressed, &callback_data);
    }
}


struct saction* keyboard_module_get_on_key_pressed() {
    return &keyboard_module.on_key_pressed;
}

