//
// Created by nikita on 06.12.2026.
//

#include "vm_module.h"
#include "process/vm_process.h"
#include "../../../lib/glist.h"
#include "compiler/vm_compiler.h"

static void vm_module_on_create();
static void vm_module_on_destroy();
static void vm_module_on_tick();

const struct module_vtable vm_module_vtable = {
    .name = "vm",
    .on_create = vm_module_on_create,
    .on_destroy = vm_module_on_destroy,
    .on_tick = vm_module_on_tick
};
struct vm_module {
    struct module base;
    struct glist processes;
} vm_module;


static void vm_module_on_create() {
    vm_compiler_create();
    vm_module.processes = glist_create();
}
static void vm_module_on_destroy() {
    for (uint64_t i = 0; i < glist_count(&vm_module.processes); i++) {
        struct vm_process *process = glist_get(&vm_module.processes, i);
        vm_process_destroy(process);
    }
    glist_destroy(&vm_module.processes);
    vm_compiler_destroy();
}

struct vm_process* vm_module_start_process(const char16_t* name, const char* script, void (*stdout)(char c), void (*finalizer)(const struct vm_process_state *state)) {
    if (!glist_add(&vm_module.processes, NULL)) {
        if (finalizer) {
            const struct vm_process_state process_state = {
                .status = vm_process_status_vm_error,
                .vm_error = vm_error_insufficient_memory
            };
            finalizer(&process_state);
        }
        return NULL;
    }

    struct vm_process *process = vm_process_create(name, script, stdout, finalizer);
    if (process == NULL) {
        glist_pop_back(&vm_module.processes);
        if (finalizer) {
            const struct vm_process_state process_state = {
                .status = vm_process_status_vm_error,
                .vm_error = vm_error_insufficient_memory
            };
            finalizer(&process_state);
        }
        return NULL;
    }

    glist_set_back(&vm_module.processes, process);
    return process;
}



static void vm_module_on_tick() {
    for (uint64_t i = 0; i < glist_count(&vm_module.processes); i++) {
        struct vm_process *process = glist_get(&vm_module.processes, i);
        const struct vm_process_state* process_state = vm_process_tick(process);

        const enum vm_process_status process_status = process_state->status;
        if (process_status != vm_process_status_running) {
            vm_process_destroy(process);
            struct vm_process *last = glist_back(&vm_module.processes);
            glist_set(&vm_module.processes, i, last);
            glist_pop_back(&vm_module.processes);
            i--;
        }
    }
}