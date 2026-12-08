//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../../lib/memory.h"
#include "../../../../lib/string.h"
#include "vm_stack.h"
#include "vm_memory.h"
#include "../compiler/vm_calls.h"
#include "../compiler/vm_compiler.h"
#include "../commands/vm_commands.h"
#include "../../../../lib/math.h"

struct vm_process {
    char16_t *name;

    struct vm_process_state state;
    void (*print)(char c);
    void (*flush)();

    void (*finalizer)(const struct vm_process_state *state);

    vm_stack stack;
    vm_memory memory;
    vm_calls calls;
    uint64_t current_call;
};


struct vm_process* vm_process_create(const char16_t *name, const char *text, void (*print)(char c), void (*flush)(), void (*finalizer)(const struct vm_process_state *state)) {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    if (this == NULL) return NULL;

    this->name = strdup16(name);

    const struct vm_compiler_output output = vm_compiler_compile(text);
    if (output.ok) {
        this->state.status = vm_process_status_running;
        this->calls = output.program.calls;
    }
    else {
        this->state.status = vm_process_status_compile_error;
        this->state.compile_error = output.error.code;

        const uint32_t len = minu32(strlen(output.error.details), sizeof(this->state.details) - 1);
        memcpy(this->state.details, output.error.details, len);
        this->state.details[len] = '\0';

        this->calls = vm_calls_create();
    }

    this->print = print;
    this->flush = flush;
    this->finalizer = finalizer;

    this->stack = vm_stack_create();
    this->memory = vm_memory_create();
    this->current_call = 0;

    return this;
}
void vm_process_destroy(struct vm_process* this) {
    if (this->finalizer) this->finalizer(&this->state);
    vm_calls_destroy(&this->calls);
    vm_memory_destroy(&this->memory);
    vm_stack_destroy(&this->stack);
    free(this->name);
    free(this);
}


struct vm_process_state* vm_process_tick(struct vm_process* this, uint64_t ops_number) {
    while (true) {
        if (this->state.status != vm_process_status_running) {
            return &this->state;
        }
        if (this->current_call >= vm_calls_count(&this->calls)) {
            this->state.status = vm_process_status_finished;
            uint64_t code = 0;
            vm_stack_pop_n(&this->stack, (uint8_t*)&code, 8);
            this->state.exit_code = code;
            return &this->state;
        }
        const struct vm_call *call = vm_calls_get(&this->calls, this->current_call);
        const struct vm_command* cmd = &vm_commands[call->command];
        const union vm_dvar imm = call->imm;
        cmd->execute(this, imm);
        this->current_call++;
        if (cmd->cost >= ops_number) {
            break;
        }
        ops_number -= cmd->cost;
    }
    return &this->state;
}

void vm_process_kill(struct vm_process* this) {
    this->state.status = vm_process_status_killed;
}

const char16_t* vm_process_get_name(const struct vm_process* this) {
    return this->name;
}

void vm_process_set_current_call(struct vm_process* this, const uint64_t current_call) {
    this->current_call = current_call;
}
void vm_process_raise_runtime_error(struct vm_process* this, const enum vm_runtime_error code) {
    this->state = (struct vm_process_state) {
        .status = vm_process_status_runtime_error,
        .runtime_error = code
    };
    snprintf(this->state.details, sizeof(this->state.details), "Call %llu (%s)", this->current_call, vm_commands[vm_calls_get(&this->calls, this->current_call)->command].name);
}
void vm_process_print(const struct vm_process* this, const char c) {
    return this->print(c);
}
void vm_process_flush(const struct vm_process* this) {
    return this->flush();
}

vm_stack* vm_process_get_stack(struct vm_process* this) {
    return &this->stack;
}
vm_memory* vm_process_get_memory(struct vm_process* this) {
    return &this->memory;
}
uint64_t vm_process_get_current_call(const struct vm_process* this) {
    return this->current_call;
}