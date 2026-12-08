//
// Created by nikita on 08.12.2026.
//


#include "vmcmd_rand.h"

#include "../../../../random_module.h"


void vmcmd_srandu64(struct vm_process* process, const union vm_dvar imm) {
    uint64_t value;
    uint8_t ok = random_module_next_secure(&value);
    vm_stack* stack = vm_process_get_stack(process);
    if (!vm_stack_push_n(stack, (uint8_t*)&value, 8)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
    if (!vm_stack_push_n(stack, (uint8_t*)&ok, 1)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}
void vmcmd_srandi64(struct vm_process* process, const union vm_dvar imm) {
    vmcmd_srandu64(process, imm); // Interpreting uint64_t as int64_t is safe
}