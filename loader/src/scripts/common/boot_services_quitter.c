//
// Created by nikita on 20.12.2026.
//

#include "boot_services_quitter.h"
#include <shared/cpu.h>
#include <shared/memory.h>


#define BOOT_MEMORY_MAP_RAW_MAX_BYTES (256 * 1024)

static _Alignas(boot_memory_descriptor) uint8_t buffer[BOOT_MEMORY_MAP_RAW_MAX_BYTES];


static boot_memory_region_type boot_services_quitter_region_type(EFI_MEMORY_TYPE type);
static void boot_services_quitter_normalize_memory_map(boot_memory_map *memory_map, uint64_t size, uint64_t descriptor_size);


void boot_services_quitter_execute(const efi_context *efi_context, boot_memory_map *memory_map) {
    const EFI_HANDLE image_handle = efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;
    while (true) {
        uint64_t size = sizeof(buffer);
        uint64_t key;
        uint64_t descriptor_size;
        uint32_t descriptor_version;
        EFI_STATUS status = boot_services->GetMemoryMap(
            &size,
            (EFI_MEMORY_DESCRIPTOR *)buffer,
            &key,
            &descriptor_size,
            &descriptor_version
        );
        if (EFI_ERROR(status) || size > sizeof(buffer) || descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR) ||
            size % descriptor_size != 0 || descriptor_version != EFI_MEMORY_DESCRIPTOR_VERSION) {
            cpu_hard_hlt();
        }

        status = boot_services->ExitBootServices(image_handle, key);
        if (status == EFI_INVALID_PARAMETER) {
            continue;
        }
        if (status != EFI_SUCCESS) {
            cpu_hard_hlt();
        }
        cpu_cli();

        /* Some firmware needs the virtual-address transition before runtime reset works.
         * Identity addresses preserve the existing mapping while triggering pointer conversion.
         * Use the exact raw map accepted by ExitBootServices; boot services are no longer available here.
         */
        for (uint64_t offset = 0; offset < size; offset += descriptor_size) {
            EFI_MEMORY_DESCRIPTOR *descriptor = (EFI_MEMORY_DESCRIPTOR *)(buffer + offset);
            if (descriptor->Attribute & EFI_MEMORY_RUNTIME) {
                descriptor->VirtualStart = descriptor->PhysicalStart;
            }
        }
        status = efi_context->system_table->RuntimeServices->SetVirtualAddressMap(
            size,
            descriptor_size,
            descriptor_version,
            (EFI_MEMORY_DESCRIPTOR *)buffer
        );
        if (status != EFI_SUCCESS && status != EFI_UNSUPPORTED) {
            cpu_hard_hlt();
        }

        boot_services_quitter_normalize_memory_map(memory_map, size, descriptor_size);
        return;
    }
}


static boot_memory_region_type boot_services_quitter_region_type(const EFI_MEMORY_TYPE type) {
    switch (type) {
        case EfiLoaderCode:
            return boot_memory_loader_code;
        case EfiLoaderData:
            return boot_memory_loader_data;
        case EfiBootServicesCode:
            return boot_memory_boot_services_code;
        case EfiBootServicesData:
            return boot_memory_boot_services_data;
        case EfiRuntimeServicesCode:
            return boot_memory_runtime_services_code;
        case EfiRuntimeServicesData:
            return boot_memory_runtime_services_data;
        case EfiConventionalMemory:
            return boot_memory_conventional;
        case EfiUnusableMemory:
            return boot_memory_unusable;
        case EfiACPIReclaimMemory:
            return boot_memory_acpi_reclaim;
        case EfiACPIMemoryNVS:
            return boot_memory_acpi_nvs;
        case EfiMemoryMappedIO:
            return boot_memory_mmio;
        case EfiMemoryMappedIOPortSpace:
            return boot_memory_mmio_port_space;
        case EfiPalCode:
            return boot_memory_pal_code;
        case EfiPersistentMemory:
            return boot_memory_persistent;
        case EfiUnacceptedMemoryType:
            return boot_memory_unaccepted;
        case EfiReservedMemoryType:
        case EfiMaxMemoryType:
            return boot_memory_reserved;
    }
    return boot_memory_reserved;
}
static void boot_services_quitter_normalize_memory_map(boot_memory_map *memory_map, const uint64_t size, const uint64_t descriptor_size) {
    boot_memory_descriptor *descriptors = (boot_memory_descriptor *)buffer;
    const uint64_t descriptors_num = size / descriptor_size;
    for (uint64_t i = 0; i < descriptors_num; i++) {
        EFI_MEMORY_DESCRIPTOR source;
        memcpy(&source, buffer + i * descriptor_size, sizeof(source));
        const boot_memory_descriptor descriptor = {
            .type = boot_services_quitter_region_type(source.Type),
            .physical_start = source.PhysicalStart,
            .number_of_pages = source.NumberOfPages,
        };
        memcpy(descriptors + i, &descriptor, sizeof(descriptor));
    }
    memory_map->descriptors = descriptors;
    memory_map->descriptors_num = descriptors_num;
}
