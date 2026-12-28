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
    disk_create(efi_context);
    power_create(efi_context);
}


static void engine_destroy() {
    power_destroy();
    disk_destroy();
    keyboard_destroy();
    memory_destroy();
    printer_destroy();
}


_Noreturn void engine_start() {
    bool recovery_started = extended_mode_helper_execute();

    while (!boot_attempt_execute(engine.efi_context, &engine.boot_info, &engine.kernel_image)) {
        extended_mode_execute(!recovery_started);
        recovery_started = true;
    }

    engine_destroy();
    boot_services_quitter_execute(engine.efi_context, &engine.boot_info.memory_map);
    elf_image_run(&engine.kernel_image, &engine.boot_info);
    cpu_hard_hlt();
}
