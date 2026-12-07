#include "keyboard_module.h"
#include "efi_printer_module.h"
#include "../../core/engine_context.h"
#include "../../core/engine.h"
#include "../../lib/saction.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
static void keyboard_module_on_tick();
const struct module_vtable keyboard_module_vtable = {
    .name = "keyboard",
    .on_create = keyboard_module_on_create,
    .on_destroy = keyboard_module_on_destroy,
    .on_tick = keyboard_module_on_tick
};


struct keyboard_module {
    struct module base;
    EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *input_ex;
    typeof(((EFI_SYSTEM_TABLE *)0)->ConIn) input_legacy;
    bool ok;
    struct saction on_key_pressed;
} keyboard_module;


static void keyboard_module_on_create() {
    const struct engine_context *context = engine_get_context();
    const EFI_SYSTEM_TABLE *system_table = context->system_table;
    const EFI_BOOT_SERVICES *boot_services = system_table->BootServices;
    EFI_GUID input_ex_guid = EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL_GUID;

    EFI_STATUS status = EFI_NOT_FOUND;
    if (system_table->ConsoleInHandle != NULL) {
        status = boot_services->HandleProtocol(
            system_table->ConsoleInHandle,
            &input_ex_guid,
            (VOID**)&keyboard_module.input_ex
        );
    }

    if (EFI_ERROR(status) || keyboard_module.input_ex == NULL) {
        status = boot_services->LocateProtocol(&input_ex_guid, NULL, (VOID**)&keyboard_module.input_ex);
    }

    if (EFI_ERROR(status) || keyboard_module.input_ex == NULL) {
        keyboard_module.input_ex = NULL;
        keyboard_module.input_legacy = system_table->ConIn;
        if (keyboard_module.input_legacy == NULL) {
            keyboard_module.ok = false;
            return;
        }
    }

    if (keyboard_module.input_ex != NULL) {
        keyboard_module.input_ex->Reset(keyboard_module.input_ex, FALSE);
    }
    else if (keyboard_module.input_legacy != NULL) {
        keyboard_module.input_legacy->Reset(keyboard_module.input_legacy, FALSE);
    }

    keyboard_module.on_key_pressed = saction_create();
    keyboard_module.ok = true;
}

static void keyboard_module_on_destroy() {
    if (!keyboard_module.ok) {
        return;
    }
    saction_destroy(&keyboard_module.on_key_pressed);
    keyboard_module.ok = false;
}

static void keyboard_module_on_tick() {
    if (!keyboard_module.ok) {
        return;
    }

    for (int i = 0; i < 32; ++i) {
        struct keyboard_module_on_key_pressed_callback_data callback_data = {
            .key = {0}
        };
        EFI_STATUS status;

        if (keyboard_module.input_ex) {
            status = keyboard_module.input_ex->ReadKeyStrokeEx(
                keyboard_module.input_ex,
                &callback_data.key
            );
        }
        else {
            status = keyboard_module.input_legacy->ReadKeyStroke(
                keyboard_module.input_legacy,
                &callback_data.key.Key
            );
        }

        if (EFI_ERROR(status)) {
            break;
        }

        saction_invoke(&keyboard_module.on_key_pressed, &callback_data);
    }
}


struct saction* keyboard_module_get_on_key_pressed() {
    return &keyboard_module.on_key_pressed;
}
