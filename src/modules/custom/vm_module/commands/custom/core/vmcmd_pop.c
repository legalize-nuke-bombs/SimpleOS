//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_pop.h"


static void vmcmd_pop_impl(struct vm_process* process, const uint64_t size) {
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, NULL, size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
}

void vmcmd_pop8(struct vm_process* process, const union vm_dvar imm)  { (void)imm; vmcmd_pop_impl(process, 1); }
void vmcmd_pop16(struct vm_process* process, const union vm_dvar imm) { (void)imm; vmcmd_pop_impl(process, 2); }
void vmcmd_pop32(struct vm_process* process, const union vm_dvar imm) { (void)imm; vmcmd_pop_impl(process, 4); }
void vmcmd_pop64(struct vm_process* process, const union vm_dvar imm) { (void)imm; vmcmd_pop_impl(process, 8); }
