//
// Created by nikita on 20.12.2026.
//

#include "engine.h"
#include <shared/cpu.h>
#include "modules/printer.h"
#include "boot_info.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/ram_fs_loader.h"
#include <shared/elf/elf.h>
#include <shared/string.h>
#include <shared/memory.h>
#include "modules/keyboard.h"
#include "scripts/extended_mode.h"


#define EXTENDED_MODE_WAIT_MS 10


static struct {
    const efi_context *efi_context;
    boot_info boot_info;
    struct elf_image kernel_image;
    struct {
        uint8_t buffer[256 * 1024];
        uint64_t size;
        uint64_t key;
        uint64_t descriptor_size;
        uint32_t descriptor_version;
    } firmware_memory_map;
} engine;

static bool engine_load_kernel();
static bool engine_capture_framebuffer();
static bool engine_exit_boot_services();
static void engine_extended_mode_helper();

void engine_create(const efi_context *efi_context) {
    engine.efi_context = efi_context;
    engine.boot_info = (boot_info){
        .magic = BOOT_INFO_MAGIC,
        .version = BOOT_INFO_VERSION,
    };
    printer_create(efi_context);
    memory_create(efi_context);
    keyboard_create(efi_context);
    disk_create(efi_context);
    ram_fs_loader_create(engine.efi_context, &engine.boot_info);
}


static void engine_destroy() {
    ram_fs_loader_destroy();
    disk_destroy();
    keyboard_destroy();
    memory_destroy();
    printer_destroy();
}


void engine_start() {
    engine_extended_mode_helper();

    ram_fs_loader_start();
    if (!engine_load_kernel()) {
        printer_println("Failed to load kernel.elf.");
        printer_flush();
        cpu_hard_hlt();
    }
    if (!engine_capture_framebuffer()) {
        printer_println("Failed to acquire framebuffer.");
        printer_flush();
        cpu_hard_hlt();
    }

    engine_destroy();
    cpu_cli();
    if (!engine_exit_boot_services()) {
        cpu_hard_hlt();
    }
    elf_image_run(&engine.kernel_image, &engine.boot_info);
    cpu_hard_hlt();
}

static void *engine_kernel_allocate(const uint64_t size) {
    return memory_allocate_paged(&memory_handoff, size);
}

static bool engine_kernel_free(void *memory, const uint64_t size) {
    return memory_free_paged(&memory_handoff, memory, size);
}

static bool engine_load_kernel() {
    const boot_file *kernel = NULL;
    for (uint64_t i = 0; i < engine.boot_info.ram_fs.files_num; i++) {
        if (strcmp(engine.boot_info.ram_fs.files[i].name, "kernel.elf") == 0) {
            kernel = &engine.boot_info.ram_fs.files[i];
            break;
        }
    }
    if (kernel == NULL) {
        return false;
    }

    const struct elf_allocator allocator = {
        .allocate = engine_kernel_allocate,
        .free = engine_kernel_free,
    };
    return elf_image_create(&engine.kernel_image, kernel->data, kernel->size, MPAGE_SIZE, allocator) == elf_status_ok;
}

static bool engine_capture_framebuffer() {
    const EFI_BOOT_SERVICES *boot_services = engine.efi_context->system_table->BootServices;
    EFI_GUID graphics_output_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *graphics_output = NULL;

    const EFI_STATUS status = boot_services->LocateProtocol(
        &graphics_output_guid,
        NULL,
        (void**)&graphics_output
    );
    if (EFI_ERROR(status) || graphics_output == NULL || graphics_output->Mode == NULL ||
        graphics_output->Mode->Info == NULL) {
        return false;
        }

    engine.boot_info.framebuffer = (boot_framebuffer){
        .address = graphics_output->Mode->FrameBufferBase,
        .width = graphics_output->Mode->Info->HorizontalResolution,
        .height = graphics_output->Mode->Info->VerticalResolution,
        .pitch = graphics_output->Mode->Info->PixelsPerScanLine,
    };
    return engine.boot_info.framebuffer.address != 0 && engine.boot_info.framebuffer.width != 0 &&
        engine.boot_info.framebuffer.height != 0 && engine.boot_info.framebuffer.pitch != 0;
}


static bool engine_capture_memory_map() {
    if (engine.firmware_memory_map.size > sizeof(engine.firmware_memory_map.buffer) ||
        engine.firmware_memory_map.descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) {
        return false;
    }

    engine.boot_info.memory_map.descriptors_num = 0;
    for (uint64_t offset = 0;
         offset + engine.firmware_memory_map.descriptor_size <= engine.firmware_memory_map.size;
         offset += engine.firmware_memory_map.descriptor_size) {
        if (engine.boot_info.memory_map.descriptors_num >= BOOT_MEMORY_MAP_DESCRIPTORS_MAX_NUM) {
            return false;
        }

        EFI_MEMORY_DESCRIPTOR source;
        memcpy(&source, engine.firmware_memory_map.buffer + offset, sizeof(source));
        const uint64_t index = engine.boot_info.memory_map.descriptors_num++;
        engine.boot_info.memory_map.descriptors[index] = (boot_memory_descriptor){
            .type = source.Type,
            .physical_start = source.PhysicalStart,
            .virtual_start = source.VirtualStart,
            .number_of_pages = source.NumberOfPages,
            .attributes = source.Attribute,
        };
    }
    return true;
}

static bool engine_exit_boot_services() {
    const EFI_HANDLE image_handle = engine.efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = engine.efi_context->system_table->BootServices;
    while (true) {
        engine.firmware_memory_map.size = sizeof(engine.firmware_memory_map.buffer);
        uint64_t status = boot_services->GetMemoryMap(
            &engine.firmware_memory_map.size,
            (EFI_MEMORY_DESCRIPTOR *)engine.firmware_memory_map.buffer,
            &engine.firmware_memory_map.key,
            &engine.firmware_memory_map.descriptor_size,
            &engine.firmware_memory_map.descriptor_version
        );
        if (EFI_ERROR(status) || !engine_capture_memory_map()) {
            return false;
        }
        status = boot_services->ExitBootServices(image_handle, engine.firmware_memory_map.key);
        if (status == 0) {
            return true;
        }
    }
}


static void engine_extended_mode_helper() {
    for (uint64_t i = 0; i < EXTENDED_MODE_WAIT_MS; i++) {
        const uint64_t ms = EXTENDED_MODE_WAIT_MS;
        EFI_INPUT_KEY key;
        if (keyboard_wait_for_key_timeout(ms, &key)) {
            if (key.UnicodeChar == u's' || key.UnicodeChar == u'S') {
                return extended_mode_create();
            }
        }
    }
}