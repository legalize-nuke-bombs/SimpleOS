//
// Created by nikita on 20.12.2026.
//

#include "engine.h"
#include "modules/printer.h"
#include <loader/boot_info.h>
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/keyboard.h"
#include "modules/power.h"
#include "scripts/common/boot_attempt.h"
#include "scripts/common/boot_services_quitter.h"
#include "scripts/extended_mode/extended_mode.h"
#include "scripts/extended_mode/extended_mode_helper.h"
#include <shared/cpu.h>
#include <shared/elf/elf.h>


static struct {
    const efi_context *efi_context;
    boot_info boot_info;
    struct elf_image kernel_image;
    EFI_STATUS disk_status;
} engine;

void engine_create(const efi_context *efi_context) {
    engine.efi_context = efi_context;
    engine.boot_info = (boot_info){
        .magic = BOOT_INFO_MAGIC,
        .version = BOOT_INFO_VERSION,
    };
    printer_create(efi_context);
    memory_create(efi_context);
    keyboard_create(efi_context);
    power_create(efi_context);
    engine.disk_status = disk_create(efi_context);
}


static void engine_destroy() {
    power_destroy();
    disk_destroy();
    keyboard_destroy();
    if (!memory_destroy()) {
        printer_println("Loader memory leak detected.");
        printer_flush();
        cpu_hard_hlt();
    }
    printer_destroy();
}


_Noreturn void engine_start() {
    bool recovery_started = extended_mode_helper_execute();

    while (true) {
        if (EFI_ERROR(engine.disk_status)) {
            printer_print("Disk initialization failed, status=0x");
            printer_print_hex(engine.disk_status);
            printer_println(".");
            engine.disk_status = disk_create(engine.efi_context);
            if (EFI_ERROR(engine.disk_status)) {
                extended_mode_execute(!recovery_started);
                recovery_started = true;
            }
            continue;
        }
        if (boot_attempt_execute(engine.efi_context, &engine.boot_info, &engine.kernel_image)) {
            break;
        }
        extended_mode_execute(!recovery_started);
        recovery_started = true;
    }

    engine_destroy();
    boot_services_quitter_execute(engine.efi_context, &engine.boot_info.memory_map);
    elf_image_run(&engine.kernel_image, &engine.boot_info);
    cpu_hard_hlt();
}
