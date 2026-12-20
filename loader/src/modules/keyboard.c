//
// Created by nikita on 20.12.2026.
//

#include "keyboard.h"


static struct {
    EFI_BOOT_SERVICES *boot_services;
    SIMPLE_INPUT_INTERFACE *input;
} keyboard;


void keyboard_create(const efi_context *efi_context) {
    keyboard.boot_services = efi_context->system_table->BootServices;
    keyboard.input = efi_context->system_table->ConIn;
}
void keyboard_destroy() {

}


bool keyboard_wait_for_key(const uint64_t ms, EFI_INPUT_KEY *out) {
    EFI_EVENT events[2];
    UINTN event_index;
    bool pressed = false;

    keyboard.boot_services->CreateEvent(EVT_TIMER, TPL_CALLBACK, NULL, NULL, &events[1]);
    keyboard.boot_services->SetTimer(events[1], TimerRelative, ms * 10000);
    events[0] = keyboard.input->WaitForKey;

    keyboard.boot_services->WaitForEvent(2, events, &event_index);

    EFI_INPUT_KEY key = {0};
    if (event_index == 0) {
        if (keyboard.input->ReadKeyStroke(keyboard.input, &key) == EFI_SUCCESS) {
            pressed = true;
        }
    }

    keyboard.boot_services->CloseEvent(events[1]);
    if (out) {
        *out = key;
    }
    return pressed;
}
