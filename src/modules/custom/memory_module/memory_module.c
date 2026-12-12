//
// Created by nikita on 12.12.2026.
//

#include "memory_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_runtime_context.h"


static void memory_module_on_start();
static void memory_module_on_stop();
const struct module_vtable memory_module_vtable = {
    .name = "memory",
    .on_start = memory_module_on_start,
    .on_stop = memory_module_on_stop,
};
struct memory_module {
    struct module base;
} memory_module;


static void memory_module_on_start() {
    struct memory_map* memory_map = &engine_get_runtime_context()->memory_map;
}
static void memory_module_on_stop() {

}