//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"
#include "../../../lib/sstack.h"

SSTACK_DEFINE(sstack64, uint64_t, 256)

struct vm_process {
    const char16_t *name;
    sstack64 stack;
};


struct vm_process* vm_process_create(const char16_t *name, const char *script) {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    this->name = strdup16(name);
    this->stack = sstack64_create();
    return this;
}
void vm_process_destroy(struct vm_process* this) {
    sstack64_destroy(&this->stack);
    free(this);
}


struct vm_process_state vm_process_tick(struct vm_process* this) {
    const struct vm_process_state state = {
        .status = vm_process_status_done,
        .exit_code = 993
    };
    return state;
}

const char16_t* vm_process_get_name(const struct vm_process* this) {
    return this->name;
}