//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"
#include "../../../lib/sstack.h"

SSTACK_DEFINE(sstack64, uint64_t, 256)

struct vm_process {
    char16_t *name;

    struct vm_process_state state;
    void (*handle_output)(char c);
    void (*handle_finished)(const struct vm_process_state *state);

    sstack64 stack;
};


struct vm_process* vm_process_create(const char16_t *name, const char *script, void (*handle_output)(char c), void (*handle_finished)(const struct vm_process_state *state)) {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    this->name = strdup16(name);

    this->state = (struct vm_process_state){
        .status = vm_process_status_running,
    };
    this->handle_output = handle_output;
    this->handle_finished = handle_finished;

    this->stack = sstack64_create();

    return this;
}
void vm_process_destroy(struct vm_process* this) {
    if (this->handle_finished) this->handle_finished(&this->state);
    sstack64_destroy(&this->stack);
    free(this->name);
    free(this);
}


struct vm_process_state vm_process_tick(struct vm_process* this) {
    this->state = (struct vm_process_state){
        .status = vm_process_status_finished,
        .exit_code = 7777
    };
    const char* message = "hello (:\n";
    while (*message != '\0') {
        this->handle_output(*message);
        message++;
    }
    return this->state;
}

const char16_t* vm_process_get_name(const struct vm_process* this) {
    return this->name;
}