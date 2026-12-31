//
// Created by nikita on 06.12.2026.
//

#include <loader/boot_info.h>
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>


static boot_info kernel_boot_info;


_Noreturn void _start(const boot_info *info) {
    if (info == nullptr || info->magic != BOOT_INFO_MAGIC || info->version != BOOT_INFO_VERSION) {
        cpu_hard_hlt();
    }
    kernel_boot_info = *info;

    struct engine_boot_context engine_boot_context = {
        .info = &kernel_boot_info,
    };

    engine_create(&engine_boot_context);
    engine_start();
    engine_stop();
    engine_destroy();
}
