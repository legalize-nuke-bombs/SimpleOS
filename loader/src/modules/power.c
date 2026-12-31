//
// Created by nikita on 20.12.2026.
//

#include "power.h"
#include <shared/memory.h>


typedef void (EFIAPI *power_reset_system)(
    EFI_RESET_TYPE type,
    EFI_STATUS status,
    UINTN data_size,
    void *reset_data
);


static struct {
    power_reset_system reset_system;
} power;


static bool power_reset(EFI_RESET_TYPE type);


void power_create(const efi_context *efi_context) {
    memcpy(&power.reset_system, &efi_context->system_table->RuntimeServices->ResetSystem, sizeof(power.reset_system));
}
void power_destroy() {
    power.reset_system = nullptr;
}


bool power_off() {
    return power_reset(EfiResetShutdown);
}
bool power_reboot() {
    return power_reset(EfiResetCold);
}


static bool power_reset(const EFI_RESET_TYPE type) {
    if (power.reset_system == nullptr) {
        return false;
    }
    power.reset_system(type, EFI_SUCCESS, 0, nullptr);
    return false;
}
