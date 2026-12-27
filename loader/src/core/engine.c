//
// Created by nikita on 20.12.2026.
//

#include "engine.h"
#include <shared/cpu.h>
#include "modules/printer.h"
#include <loader.h>
#include "modules/disk.h"
#include "modules/memory.h"
#include <shared/elf/elf.h>
#include "modules/keyboard.h"
#include "modules/power.h"
#include "scripts/common/tsc_calibration.h"
#include "scripts/common/boot_services_quitter.h"
#include "scripts/common/framebuffer_loader.h"
#include "scripts/common/kernel_loader.h"
#include "scripts/common/initramfs_loader.h"
#include "scripts/extended_mode/extended_mode_helper.h"


static struct {
    const efi_context *efi_context;
    boot_info boot_info;
    struct elf_image kernel_image;
} engine;

void engine_create(const efi_context *efi_context) {
    engine.efi_context = efi_context;
    engine.boot_info = (boot_info){
        .magic = BOOT_INFO_MAGIC,
        .version = BOOT_INFO_VERSION,
        .runtime.reset_system = (boot_reset_system)efi_context->system_table->RuntimeServices->ResetSystem,
        .runtime.get_time = (boot_get_time)efi_context->system_table->RuntimeServices->GetTime,
    };
    printer_create(efi_context);
    memory_create(efi_context);
    keyboard_create(efi_context);
    disk_create(efi_context);
    power_create(efi_context);
    engine.boot_info.tsc_frequency = tsc_calibration_measure(efi_context);
}


static void engine_destroy() {
    power_destroy();
    disk_destroy();
    keyboard_destroy();
    memory_destroy();
    printer_destroy();
}


void engine_start() {
    extended_mode_helper_execute();

    initramfs_loader_execute(&engine.boot_info.initramfs);
    kernel_loader_execute(&engine.boot_info.initramfs, &engine.kernel_image);
    framebuffer_loader_execute(engine.efi_context, &engine.boot_info.framebuffer);

    engine_destroy();
    cpu_cli();
    boot_services_quitter_execute(engine.efi_context, &engine.boot_info.memory_map);
    engine.boot_info.runtime.reset_system = (boot_reset_system)engine.efi_context->system_table->RuntimeServices->ResetSystem;
    engine.boot_info.runtime.get_time = (boot_get_time)engine.efi_context->system_table->RuntimeServices->GetTime;
    elf_image_run(&engine.kernel_image, &engine.boot_info);
    cpu_hard_hlt();
}
