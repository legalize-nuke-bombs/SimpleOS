//
// Created by nikita on 07.12.2026.
//


#include "vmcmd_store.h"
#include "../../../../../../lib/math.h"


static void vmcmd_store(struct vm_process* process, const uint64_t value_size) {
    vm_stack *stack = vm_process_get_stack(process);
    vm_memory *memory = vm_process_get_memory(process);
    uint8_t buf[value_size];
    if (!vm_stack_pop_n(stack, buf, value_size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
    uint64_t addr;
    if (!vm_stack_pop_n(stack, (uint8_t*)&addr, sizeof(uint64_t))) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption);
        return;
    }
    if (!vm_memory_resize(memory, maxu64(addr + value_size, vm_memory_count(memory)))) {
        vm_process_raise_runtime_error(process, vm_runtime_error_insufficient_memory);
        return;
    }
    vm_memory_set_n(memory, addr, buf, value_size);
}

void vmcmd_store8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_store(process, 1); }
void vmcmd_store16(struct vm_process* process, const union vm_dvar imm) { vmcmd_store(process, 2); }
void vmcmd_store32(struct vm_process* process, const union vm_dvar imm) { vmcmd_store(process, 4); }
void vmcmd_store64(struct vm_process* process, const union vm_dvar imm) { vmcmd_store(process, 8); }