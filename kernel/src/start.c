//
// Created by nikita on 06.12.2026.
//

#include <loader/loader.h>
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>


void _start(const boot_info *info) {
    if (info == NULL || info->magic != BOOT_INFO_MAGIC || info->version != BOOT_INFO_VERSION) {
        cpu_hard_hlt();
    }

    struct engine_boot_context engine_boot_context = {
        .info = info,
    };

    engine_create(&engine_boot_context);
    engine_start();
    engine_stop();
    engine_destroy();
}
