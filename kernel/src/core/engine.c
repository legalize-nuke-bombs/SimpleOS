//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_boot_context.h"
#include "modules/module_manager.h"
#include "modules/core/logger_module/logger_module.h"
#include "version.h"
#include <shared/cpu.h>
#include "modules/core/panic_module/panic_module.h"


static struct engine {
    const char *name;
    struct engine_boot_context *boot_context;
    volatile bool running;
} engine;


static void engine_power_off_system();


void engine_create(struct engine_boot_context *context) {
    engine.name = "engine";
    engine.boot_context = context;
    LOG(INFO, "SimpleOS kernel %s is creating...", VERSION_STR);
    cpu_cli();
    module_manager_create();
}
void engine_destroy() {
    LOG(INFO, "Engine is destroying...");
    module_manager_destroy();
    engine_power_off_system();
}







void engine_start() {
    LOG(INFO, "Engine is starting...");
    engine.running = true;
    module_manager_start();
    cpu_sti();
    while (engine.running) {
        cpu_hlt();
    }
}
void engine_stop() {
    LOG(INFO, "Engine is stopping...");
    cpu_cli();
    module_manager_stop();
}







struct engine_boot_context* engine_get_boot_context() {
    return engine.boot_context;
}
void engine_mark_stop() {
    engine.running = false;
}




static void engine_power_off_system() {
    LOG(INFO, "Engine is powering off...");
    const boot_reset_system reset_system = engine.boot_context->info->runtime.reset_system;
    if (reset_system != NULL) {
        reset_system(BOOT_RESET_SHUTDOWN, 0, 0, NULL);
    }
    PANIC(engine.name, "Poweroff failed")
}