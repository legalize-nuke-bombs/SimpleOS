//
// Created by nikita on 20.12.2026.
//

#include "power.h"


static struct {
    EFI_RUNTIME_SERVICES *runtime_services;
} power;


void power_create(const efi_context *efi_context) {
    power.runtime_services = efi_context->system_table->RuntimeServices;
}
void power_destroy() {
    power.runtime_services = NULL;
}


static bool power_reset(const EFI_RESET_TYPE type) {
    if (power.runtime_services == NULL) {
        return false;
    }
    const EFI_STATUS status = power.runtime_services->ResetSystem(type, EFI_SUCCESS, 0, NULL);
    return !EFI_ERROR(status);
}

bool power_off() {
    return power_reset(EfiResetShutdown);
}
bool power_reboot() {
    return power_reset(EfiResetCold);
}
