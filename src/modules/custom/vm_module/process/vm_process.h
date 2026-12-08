//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_VM_PROCESS_H
#define SIMPLEOS_VM_PROCESS_H

#include "vm_memory.h"
#include "../../../../lib/types.h"
#include "vm_process_state.h"
#include "vm_stack.h"

struct vm_process;

struct vm_process* vm_process_create(const char16_t *name, const char* text, void (*print)(char c), void (*flush)(), void (*finalizer)(const struct vm_process_state *state));
void vm_process_destroy(struct vm_process* this);

struct vm_process_state* vm_process_tick(struct vm_process* this, uint64_t ops_number);

void vm_process_kill(struct vm_process* this);

void vm_process_set_current_call(struct vm_process* this, uint64_t current_call);
void vm_process_raise_runtime_error(struct vm_process* this, enum vm_runtime_error code);
void vm_process_print(const struct vm_process* this, char c);
void vm_process_flush(const struct vm_process* this);

const char16_t* vm_process_get_name(const struct vm_process* this);
vm_stack* vm_process_get_stack(struct vm_process* this);
vm_memory* vm_process_get_memory(struct vm_process* this);
uint64_t vm_process_get_current_call(const struct vm_process* this);


#endif //SIMPLEOS_VM_PROCESS_H
