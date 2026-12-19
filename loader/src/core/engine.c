//
// Created by nikita on 20.12.2026.
//

#include "engine.h"

#include "cpu.h"
#include "modules/printer.h"
#include "../context/context.h"
#include "modules/memory.h"


static struct {
    const efi_context *efi_context;
    context context;
} engine;


void engine_create(const efi_context *efi_context) {
    engine.efi_context = efi_context;
    printer_create(efi_context);
    memory_create(efi_context);
}

static void engine_destroy() {
    memory_destroy();
    printer_destroy();
}


static bool engine_exit_boot_services() {
    const EFI_HANDLE image_handle = engine.efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = engine.efi_context->system_table->BootServices;
    memory_map *memory_map = &engine.context.memory_map;
    while (true) {
        memory_map->size = sizeof(memory_map->buffer);
        uint64_t status = boot_services->GetMemoryMap(
            &memory_map->size,
            (EFI_MEMORY_DESCRIPTOR *)memory_map->buffer,
            &memory_map->key,
            &memory_map->descriptor_size,
            &memory_map->descriptor_version
        );
        if (EFI_ERROR(status)) {
            return false;
        }
        status = boot_services->ExitBootServices(image_handle, memory_map->key);
        if (status == 0) {
            return true;
        }
    }
}

void engine_start() {
    printer_print(u"Hello from SimpleOS bootloader\r\n");
    cpu_cli();
    engine_destroy();
    if (!engine_exit_boot_services()) {
        return;
    }
}