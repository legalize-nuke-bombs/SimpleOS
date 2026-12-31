//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_boot_context.h"
#include "modules/module_manager.h"
#include "modules/core/logger_module/logger_module.h"
#include "name.h"
#include <shared/cpu.h>
#include <kernel/power/reset.h>
#include "modules/core/panic_module/panic_module.h"


static struct engine {
    const char *name;
    struct engine_boot_context *boot_context;
    uint32_t reset_type;
    volatile bool running;
} engine;


static _Noreturn void engine_reset_system();


void engine_create(struct engine_boot_context *context) {
    engine.name = "engine";
    engine.boot_context = context;
    engine.reset_type = SIMPLEOS_RESET_SHUTDOWN;
    cpu_cli();
    cpu_fpu_configure();
    LOG(INFO, "%s kernel %s is creating...", NAME, VERSION_STR);
    module_manager_create();
}
_Noreturn void engine_destroy() {
    LOG(INFO, "Engine is destroying...");
    module_manager_destroy();
    engine_reset_system();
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




bool engine_is_running() {
    return engine.running;
}
bool engine_mark_stop(const uint32_t reset_type) {
    if (reset_type != SIMPLEOS_RESET_COLD && reset_type != SIMPLEOS_RESET_SHUTDOWN && reset_type != SIMPLEOS_RESET_WARM) {
        return false;
    }
    engine.reset_type = reset_type;
    engine.running = false;
    return true;
}




static _Noreturn void engine_reset_system() {
    LOG(INFO, "Engine is resetting...");
    const boot_reset_system reset_system = engine.boot_context->info->runtime.reset_system;
    if (reset_system != nullptr) {
        reset_system(engine.reset_type, 0, 0, nullptr);
    }
    PANIC(engine.name, "ResetSystem failed");
}