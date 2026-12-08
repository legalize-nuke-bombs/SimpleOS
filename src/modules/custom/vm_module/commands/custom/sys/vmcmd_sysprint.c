//
// Created by nikita on 08.12.2026.
//

#include "vmcmd_sysprint.h"


void vmcmd_sysprint8(struct vm_process* process, union vm_dvar imm) {
    vm_stack *stack = vm_process_get_stack(process);
    char c;
    if (!vm_stack_pop_n(stack, (uint8_t*)&c, sizeof(c))) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
    vm_process_print(process, c);
}

void vmcmd_sysflush(struct vm_process* process, union vm_dvar imm) {
    vm_process_flush(process);
}