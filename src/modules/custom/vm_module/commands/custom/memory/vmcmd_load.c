//
// Created by nikita on 07.12.2026.
//


#include "vmcmd_load.h"


static void vmcmd_load(struct vm_process* process, const uint64_t addr, const uint64_t size) {
    vm_stack *stack = vm_process_get_stack(process);
    const vm_memory *memory = vm_process_get_memory(process);
    uint8_t buf[size];
    if (!vm_memory_get_n(memory, addr, buf, size)) {
        return;
    }
    if (!vm_stack_push_n(stack, buf, size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}

void vmcmd_load8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_load(process, imm.u64, 1); }
void vmcmd_load16(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, imm.u64, 2); }
void vmcmd_load32(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, imm.u64, 4); }
void vmcmd_load64(struct vm_process* process, const union vm_dvar imm) { vmcmd_load(process, imm.u64, 8); }
