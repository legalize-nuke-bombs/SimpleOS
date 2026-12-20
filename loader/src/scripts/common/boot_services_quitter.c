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
            return;
        }
    }
}
