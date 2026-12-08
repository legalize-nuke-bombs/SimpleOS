//
// Created by nikita on 06.12.2026.
//

#include "engine.h"

#include "engine_context.h"
#include "../modules/module_manager.h"


static struct engine {
    struct engine_context *context;
    bool running;
} engine;


void engine_create(struct engine_context *context) {
    engine.context = context;
    module_manager_create();
}
void engine_destroy() {
    module_manager_destroy();
}

void engine_run() {
    engine.context->system_table->BootServices->SetWatchdogTimer(0, 0, 0, NULL);
    engine.running = true;
    module_manager_start();
    while (engine.running) {
        module_manager_tick();
    }
    module_manager_stop();
}


struct engine_context* engine_get_context() {
    return engine.context;
}


void engine_halt() {
    engine.running = false;
}