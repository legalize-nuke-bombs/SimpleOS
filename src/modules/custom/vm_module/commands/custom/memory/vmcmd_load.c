//
// Created by nikita on 07.12.2026.
//


#include "vmcmd_load.h"


static void vmcmd_load(struct vm_process* process, const uint64_t value_size) {
    vm_stack *stack = vm_process_get_stack(process);
    const vm_memory *memory = vm_process_get_memory(process);
    uint64_t addr;
    if (!vm_stack_pop_n(stack, (uint8_t*)(&addr), sizeof(addr))) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
    uint8_t buf[value_size];
    if (!vm_memory_get_n(memory, addr, buf, value_size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_memory_bad_access);
        return;
    }
    if (!vm_stack_push_n(stack, buf, value_size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}

void vmcmd_load8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_load(process, 1); }
void vmcmd_load16(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, 2); }
void vmcmd_load32(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, 4); }
void vmcmd_load64(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, 8); }
