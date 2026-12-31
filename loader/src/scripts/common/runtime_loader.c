#include "runtime_loader.h"
#include "modules/printer.h"
#include <shared/memory.h>


#define EFI_RT_PROPERTIES_VERSION 1
#define EFI_RT_SUPPORTED_GET_TIME 0x0001U
#define EFI_RT_SUPPORTED_RESET_SYSTEM 0x0400U

typedef struct {
    uint16_t version;
    uint16_t length;
    uint32_t runtime_services_supported;
} efi_rt_properties_table;


static const efi_rt_properties_table* runtime_loader_properties(const efi_context *efi_context, bool *valid);


bool runtime_loader_execute(const efi_context *efi_context, boot_runtime *runtime) {
    *runtime = (boot_runtime){0};
    const EFI_RUNTIME_SERVICES *services = efi_context->system_table->RuntimeServices;
    if (services == nullptr || services->GetTime == nullptr || services->ResetSystem == nullptr) {
        printer_printf("Boot failed: firmware GetTime or ResetSystem is missing.\n");
        return false;
    }

    bool properties_valid = true;
    const efi_rt_properties_table *properties = runtime_loader_properties(efi_context, &properties_valid);
    if (!properties_valid) {
        printer_printf("Boot failed: invalid firmware runtime properties table.\n");
        return false;
    }
    if (properties != nullptr && (properties->runtime_services_supported & EFI_RT_SUPPORTED_GET_TIME) == 0) {
        printer_printf("Boot failed: firmware GetTime is unsupported after ExitBootServices.\n");
        return false;
    }
    if (properties != nullptr && (properties->runtime_services_supported & EFI_RT_SUPPORTED_RESET_SYSTEM) == 0) {
        printer_printf("Boot failed: firmware ResetSystem is unsupported after ExitBootServices.\n");
        return false;
    }

    runtime->get_time = (boot_get_time)services->GetTime;
    memcpy(&runtime->reset_system, &services->ResetSystem, sizeof(runtime->reset_system));
    return true;
}


static const efi_rt_properties_table* runtime_loader_properties(const efi_context *efi_context, bool *valid) {
    static const EFI_GUID properties_guid = {
        0xEB66918A, 0x7EEF, 0x402A, {0x84, 0x2E, 0x93, 0x1D, 0x21, 0xC3, 0x8A, 0xE9}
    };
    const EFI_SYSTEM_TABLE *system_table = efi_context->system_table;
    for (uint64_t i = 0; i < system_table->NumberOfTableEntries; i++) {
        const EFI_CONFIGURATION_TABLE *entry = &system_table->ConfigurationTable[i];
        if (memcmp(&entry->VendorGuid, &properties_guid, sizeof(properties_guid)) != 0) {
            continue;
        }
        const efi_rt_properties_table *properties = entry->VendorTable;
        if (properties == nullptr || properties->version != EFI_RT_PROPERTIES_VERSION ||
            properties->length < sizeof(efi_rt_properties_table)) {
            *valid = false;
            return nullptr;
        }
        return properties;
    }
    return nullptr;
}
