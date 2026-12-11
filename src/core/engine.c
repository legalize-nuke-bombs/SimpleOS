//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_context.h"
#include "../modules/module_manager.h"
#include "../modules/custom/logger_module/logger_module.h"
#include "version.h"
#include "../lib/cpu.h"
#include "../lib/string.h"


static struct engine {
    struct engine_context *context;
    volatile bool running;
} engine;


static void engine_set_interruptions(bool value);
static bool engine_exit_boot_services();
static void engine_power_off_system();


void engine_create(struct engine_context *context) {
    // Logging intentionally designed to be safe to call even when it`s not ready
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "SimpleOS %s engine is creating...", VERSION_STR);;
    LOG(INFO, buffer);
    engine_set_interruptions(false);
    engine.context = context;
    module_manager_create();
}
void engine_destroy() {
    LOG(INFO, "Engine is destroying...");
    module_manager_destroy();
    engine_power_off_system();
}







void engine_start() {
    LOG(INFO, "Engine is starting...");
    if (!engine_exit_boot_services()) {
        return;
    }
    engine.running = true;
    module_manager_start();
    engine_set_interruptions(true);
    LOG(INFO, "Engine is ready");
    while (engine.running) {
        cpu_hlt();
    }
}
void engine_stop() {
    LOG(INFO, "Engine is stopping...");
    engine_set_interruptions(false);
    module_manager_stop();
}







struct engine_context* engine_get_context() {
    return engine.context;
}
void engine_mark_stop() {
    engine.running = false;
}




static void engine_enable_interruptions() {
    LOG(INFO, "Engine is enabling interruptions...");
    cpu_sti();
}
static void engine_disable_interruptions() {
    LOG(INFO, "Engine is disabling interruptions...");
    cpu_cli();
}
static void engine_set_interruptions(const bool value) {
    if (value) {
        engine_enable_interruptions();
    }
    else {
        engine_disable_interruptions();
    }
}



static bool engine_exit_boot_services() {
    LOG(INFO, "Engine is exiting boot services...");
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
            return true;
        }
    }
}




static void engine_triple_fault() {
    struct {
        uint16_t limit;
        uint64_t base;
    } __attribute__((packed)) idt = { 0, 0 };
    __asm__ volatile ("lidt %0; int $3" : : "m"(idt));
}
static void engine_power_off_system() {
    LOG(INFO, "Engine is powering off...");
    /* TODO
     * Proper crossplatform power off (even reboot) is hard to implement so SimpleOS temporary uses triple fault as primary exit mechanism
     */

    // TODO tf is bad for debugging
    //engine_triple_fault();

    cpu_hard_hlt();
}