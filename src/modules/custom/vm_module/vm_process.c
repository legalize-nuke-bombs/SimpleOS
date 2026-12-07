//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"
#include "script/vm_script.h"

struct vm_process {
    char16_t *name;

    struct vm_script script;

    struct vm_process_state state;
    void (*stdout)(char c);
    void (*finalizer)(const struct vm_process_state *state);
};


struct vm_process* vm_process_create(const char16_t *name, const char *text, void (*stdout)(char c), void (*finalizer)(const struct vm_process_state *state)) {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    if (this == NULL) return NULL;

    this->name = strdup16(name);

    const struct vm_script_compile_output compile_output = vm_script_create(text);
    if (compile_output.ok) {
        this->script = compile_output.script;
        this->state.status = vm_process_status_running;
    }
    else {
        this->state.status = vm_process_status_compile_error;
        this->state.vm_compile_error = compile_output.error;
    }

    this->stdout = stdout;
    this->finalizer = finalizer;

    return this;
}
void vm_process_destroy(struct vm_process* this) {
    if (this->finalizer) this->finalizer(&this->state);
    free(this->name);
    free(this);
}


struct vm_process_state* vm_process_tick(struct vm_process* this) {
    if (this->state.status != vm_process_status_running) {
        return &this->state;
    }
    if (!vm_script_tick(&this->script)) {
        this->state.status = vm_process_status_finished;
        const uint8_t *back = vm_stack_back(vm_script_get_stack(&this->script));
        this->state.exit_code = back == NULL ? 0 : *back;
    }
    return &this->state;
}

void vm_process_kill(struct vm_process* this) {
    this->state.status = vm_process_status_killed;
}

const char16_t* vm_process_get_name(const struct vm_process* this) {
    return this->name;
}