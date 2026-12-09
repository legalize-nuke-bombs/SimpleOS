//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_context.h"
#include "../lib/time.h"
#include "../modules/module_manager.h"
#include "../modules/custom/logger_module/logger_module.h"
#include "version.h"
#include "../lib/string.h"


static struct engine {
    struct engine_context *context;
    bool booted;
    bool running;
} engine;


void engine_create(struct engine_context *context) {
    // Logging intentionally designed to be safe to call even when it`s not ready
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "SimpleOS %s engine is creating...", VERSION_STR);;
    logger_module_logln(buffer);

    engine.context = context;
    module_manager_create();
}
void engine_destroy() {
    logger_module_logln("Engine is destroying...");
    logger_module_flush();
    module_manager_destroy();
    if (engine.booted) { // After booting (exiting boot services) returning to uefi is no longer safe
        engine.context->system_table->RuntimeServices->ResetSystem(
            EfiResetShutdown,
            EFI_SUCCESS,
            0,
            NULL
        );
        time_hard_sleep();
    }
}

static bool engine_exit_boot_services() {
    logger_module_logln("Engine is exiting boot services...");
    logger_module_flush();

    uint8_t memory_map_buffer[16384];
    uint64_t memory_map_size = 0;
    uint64_t map_key = 0;
    uint64_t descriptor_size = 0;
    uint32_t descriptor_version = 0;
    uint64_t status = 0;

    while (true) {
        memory_map_size = sizeof(memory_map_buffer);

        status = engine.context->system_table->BootServices->GetMemoryMap(
            &memory_map_size,
            (EFI_MEMORY_DESCRIPTOR *)memory_map_buffer,
            &map_key,
            &descriptor_size,
            &descriptor_version
        );

        if (EFI_ERROR(status)) {
            return false;
        }

        status = engine.context->system_table->BootServices->ExitBootServices(engine.context->image_handle, map_key);
        if (status == 0) {
            engine.booted = true;
            return true;
        }
    }
}

void engine_start() {
    logger_module_logln("Engine is starting...");
    logger_module_flush();
    if (!engine_exit_boot_services()) {
        return;
    }
    module_manager_start();
    logger_module_logln("Before int3...");
    logger_module_flush();
    __asm__ volatile("int3" ::: "memory");
    logger_module_logln("After int3");
    logger_module_flush();
    time_hard_sleep();
}


struct engine_context* engine_get_context() {
    return engine.context;
}
bool engine_is_booted() {
    return engine.booted;
}


void engine_stop() {
    engine.running = false;
}