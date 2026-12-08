//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_sysinfo.h"

#include "../../../../memory_module.h"


void vmcmd_sysinfo_allocations(struct vm_process* process, union vm_dvar imm) {
    vm_stack *stack = vm_process_get_stack(process);
    uint64_t res = memory_module_allocations_num();
    if (!vm_stack_push_n(stack, (uint8_t*)&res, 8)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}
void vmcmd_sysinfo_frees(struct vm_process* process, union vm_dvar imm) {
    vm_stack *stack = vm_process_get_stack(process);
    uint64_t res = memory_module_frees_num();
    if (!vm_stack_push_n(stack, (uint8_t*)&res, 8)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}
void vmcmd_sysinfo_active_allocations(struct vm_process* process, union vm_dvar imm) {
    vm_stack *stack = vm_process_get_stack(process);
    uint64_t res = memory_module_active_allocations_num();
    if (!vm_stack_push_n(stack, (uint8_t*)&res, 8)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}