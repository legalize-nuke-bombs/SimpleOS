//
// Created by nikita on 20.12.2026.
//

#include "boot_services_quitter.h"
#include <shared/cpu.h>
#include <shared/memory.h>


static struct {
    uint8_t buffer[256 * 1024];
    uint64_t size;
    uint64_t key;
    uint64_t descriptor_size;
    uint32_t descriptor_version;
} boot_services_quitter;

#define EFI_RT_PROPERTIES_SET_VIRTUAL_ADDRESS_MAP 0x0080U

typedef struct {
    uint16_t version;
    uint16_t length;
    uint32_t runtime_services_supported;
} efi_rt_properties_table;


static bool boot_services_quitter_runtime_supports(const efi_context *efi_context, const uint32_t required) {
    static const EFI_GUID rt_properties_guid = {
        0xEB66918A, 0x7EEF, 0x402A, {0x84, 0x2E, 0x93, 0x1D, 0x21, 0xC3, 0x8A, 0xE9}
    };
    const EFI_SYSTEM_TABLE *system_table = efi_context->system_table;
    for (uint64_t i = 0; i < system_table->NumberOfTableEntries; i++) {
        const EFI_CONFIGURATION_TABLE *entry = &system_table->ConfigurationTable[i];
        if (memcmp(&entry->VendorGuid, &rt_properties_guid, sizeof(rt_properties_guid)) != 0) {
            continue;
        }
        const efi_rt_properties_table *properties = entry->VendorTable;
        if (properties == NULL || properties->length < sizeof(efi_rt_properties_table)) {
            return false;
        }
        return (properties->runtime_services_supported & required) == required;
    }
    return true;
}


static bool boot_services_quitter_capture_memory_map(boot_memory_map *memory_map) {
    if (boot_services_quitter.size > sizeof(boot_services_quitter.buffer) ||
        boot_services_quitter.descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) {
        return false;
    }

    memory_map->descriptors_num = 0;
    for (uint64_t offset = 0;
         offset + boot_services_quitter.descriptor_size <= boot_services_quitter.size;
         offset += boot_services_quitter.descriptor_size) {
        if (memory_map->descriptors_num >= BOOT_MEMORY_MAP_DESCRIPTORS_MAX_NUM) {
            return false;
        }

        EFI_MEMORY_DESCRIPTOR source;
        memcpy(&source, boot_services_quitter.buffer + offset, sizeof(source));
        const uint64_t index = memory_map->descriptors_num++;
        memory_map->descriptors[index] = (boot_memory_descriptor){
            .type = source.Type,
            .physical_start = source.PhysicalStart,
            .virtual_start = source.VirtualStart,
            .number_of_pages = source.NumberOfPages,
            .attributes = source.Attribute,
        };
    }
    return true;
}


void boot_services_quitter_execute(const efi_context *efi_context, boot_memory_map *memory_map) {
    const EFI_HANDLE image_handle = efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;
    const bool set_virtual_address_map = boot_services_quitter_runtime_supports(
        efi_context,
        EFI_RT_PROPERTIES_SET_VIRTUAL_ADDRESS_MAP
    );
    while (true) {
        boot_services_quitter.size = sizeof(boot_services_quitter.buffer);
        EFI_STATUS status = boot_services->GetMemoryMap(
            &boot_services_quitter.size,
            (EFI_MEMORY_DESCRIPTOR *)boot_services_quitter.buffer,
            &boot_services_quitter.key,
            &boot_services_quitter.descriptor_size,
            &boot_services_quitter.descriptor_version
        );
        if (EFI_ERROR(status) || !boot_services_quitter_capture_memory_map(memory_map)) {
            return cpu_hard_hlt();
        }
        status = boot_services->ExitBootServices(image_handle, boot_services_quitter.key);
        if (status == 0) {
            if (!set_virtual_address_map) {
                return;
            }

            /* Some firmware needs the virtual-address transition before runtime reset works.
             * Identity addresses preserve the existing mapping while triggering pointer conversion.
             * Use the exact raw map accepted by ExitBootServices; boot services are no longer available here.
             */
            for (uint64_t offset = 0;
                 offset + boot_services_quitter.descriptor_size <= boot_services_quitter.size;
                 offset += boot_services_quitter.descriptor_size) {
                EFI_MEMORY_DESCRIPTOR *descriptor = (EFI_MEMORY_DESCRIPTOR *)(boot_services_quitter.buffer + offset);
                if (descriptor->Attribute & EFI_MEMORY_RUNTIME) {
                    descriptor->VirtualStart = descriptor->PhysicalStart;
                    memory_map->descriptors[offset / boot_services_quitter.descriptor_size].virtual_start = descriptor->PhysicalStart;
                }
            }
            status = efi_context->system_table->RuntimeServices->SetVirtualAddressMap(
                boot_services_quitter.size,
                boot_services_quitter.descriptor_size,
                boot_services_quitter.descriptor_version,
                (EFI_MEMORY_DESCRIPTOR *)boot_services_quitter.buffer
            );
            if (EFI_ERROR(status) && status != EFI_UNSUPPORTED) {
                return cpu_hard_hlt();
            }
            return;
        }
    }
}
