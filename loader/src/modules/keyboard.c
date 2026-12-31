//
// Created by nikita on 20.12.2026.
//

#include "keyboard.h"


#define KEYBOARD_STALL_US 1000


static struct {
    EFI_BOOT_SERVICES *boot_services;
    SIMPLE_INPUT_INTERFACE *input;
} keyboard;


void keyboard_create(const efi_context *efi_context) {
    keyboard.boot_services = efi_context->system_table->BootServices;
    keyboard.input = efi_context->system_table->ConIn;
}
void keyboard_destroy() {
    keyboard.boot_services = nullptr;
    keyboard.input = nullptr;
}


EFI_STATUS keyboard_wait_for_key(EFI_INPUT_KEY *out) {
    if (out == nullptr) {
        return EFI_INVALID_PARAMETER;
    }
    if (keyboard.boot_services == nullptr || keyboard.input == nullptr) {
        return EFI_NOT_STARTED;
    }

    while (true) {
        UINTN event_index = 0;
        EFI_STATUS status = keyboard.boot_services->WaitForEvent(1, &keyboard.input->WaitForKey, &event_index);
        if (EFI_ERROR(status)) {
            return status;
        }

        EFI_INPUT_KEY key;
        status = keyboard.input->ReadKeyStroke(keyboard.input, &key);
        if (status == EFI_NOT_READY) {
            continue;
        }
        if (EFI_ERROR(status)) {
            return status;
        }
        *out = key;
        return EFI_SUCCESS;
    }
}


EFI_STATUS keyboard_wait_for_key_timeout(const uint64_t ms, EFI_INPUT_KEY *out) {
    if (out == nullptr) {
        return EFI_INVALID_PARAMETER;
    }
    if (keyboard.boot_services == nullptr || keyboard.input == nullptr) {
        return EFI_NOT_STARTED;
    }

    uint64_t waited = 0;
    while (true) {
        EFI_INPUT_KEY key;
        EFI_STATUS status = keyboard.input->ReadKeyStroke(keyboard.input, &key);
        if (!EFI_ERROR(status)) {
            *out = key;
            return EFI_SUCCESS;
        }
        if (status != EFI_NOT_READY) {
            return status;
        }
        if (waited == ms) {
            return EFI_TIMEOUT;
        }

        status = keyboard.boot_services->Stall(KEYBOARD_STALL_US);
        if (EFI_ERROR(status)) {
            return status;
        }
        waited++;
    }
}
