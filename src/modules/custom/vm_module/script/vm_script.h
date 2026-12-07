//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_SCRIPT_H
#define SIMPLEOS_VM_SCRIPT_H

#include "vm_compile_error.h"
#include "vm_stack.h"
#include "../../../../lib/tlist.h"
#include "../commands/vm_call.h"

TLIST_DEFINE(vm_calls, struct vm_call)

struct vm_script {
    vm_calls calls;
    uint64_t current_call;
    vm_stack stack;
};

struct vm_script_compile_output {
    bool ok;
    union {
        struct vm_script script;
        enum vm_compile_error error;
    };
};

struct vm_script_compile_output vm_script_create(const char *text);
void vm_script_destroy(struct vm_script *this);

vm_stack* vm_script_get_stack(struct vm_script *this);

bool vm_script_tick(struct vm_script *this);

#endif //SIMPLEOS_VM_SCRIPT_H
