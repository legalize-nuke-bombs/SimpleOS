//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_j.h"


static void vmcmd_jz(struct vm_process* process, const uint64_t target, const uint64_t size, const bool forward) {
    vm_stack *stack = vm_process_get_stack(process);
    uint8_t buf[size];
    if (!vm_stack_pop_n(stack, buf, size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
    bool is_zero = true;
    for (uint64_t i = 0; i < size; i++) {
        if (buf[i] != 0) {
            is_zero = false;
            break;
        }
    }
    if (is_zero == forward) {
        vm_process_set_current_call(process, target - 1);
    }
}

void vmcmd_j(struct vm_process* process, const union vm_dvar imm) {
    // Jumping always uses -1 because process does +1 after every command
    vm_process_set_current_call(process, imm.u64 - 1);
}

void vmcmd_jz8(struct vm_process* process, const union vm_dvar imm)   { vmcmd_jz(process, imm.u64, 1, true); }
void vmcmd_jz16(struct vm_process* process, const union vm_dvar imm)  { vmcmd_jz(process, imm.u64, 2, true); }
void vmcmd_jz32(struct vm_process* process, const union vm_dvar imm)  { vmcmd_jz(process, imm.u64, 4, true); }
void vmcmd_jz64(struct vm_process* process, const union vm_dvar imm)  { vmcmd_jz(process, imm.u64, 8, true); }

void vmcmd_jnz8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_jz(process, imm.u64, 1, false); }
void vmcmd_jnz16(struct vm_process* process, const union vm_dvar imm) { vmcmd_jz(process, imm.u64, 2, false); }
void vmcmd_jnz32(struct vm_process* process, const union vm_dvar imm) { vmcmd_jz(process, imm.u64, 4, false); }
void vmcmd_jnz64(struct vm_process* process, const union vm_dvar imm) { vmcmd_jz(process, imm.u64, 8, false); }
