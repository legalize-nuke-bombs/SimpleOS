//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_add.h"


void vmcmd_addu8(struct vm_process* process, union vm_dvar imm) {
    uint8_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 1) || !vm_stack_pop_n(stack, (uint8_t*)&a, 1)) return;
    uint8_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 1);
}

void vmcmd_addu16(struct vm_process* process, union vm_dvar imm) {
    uint16_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 2) || !vm_stack_pop_n(stack, (uint8_t*)&a, 2)) return;
    uint16_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 2);
}

void vmcmd_addu32(struct vm_process* process, union vm_dvar imm) {
    uint32_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 4) || !vm_stack_pop_n(stack, (uint8_t*)&a, 4)) return;
    uint32_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 4);
}

void vmcmd_addu64(struct vm_process* process, union vm_dvar imm) {
    uint64_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 8) || !vm_stack_pop_n(stack, (uint8_t*)&a, 8)) return;
    uint64_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 8);
}

void vmcmd_addi8(struct vm_process* process, union vm_dvar imm) {
    int8_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 1) || !vm_stack_pop_n(stack, (uint8_t*)&a, 1)) return;
    int8_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 1);
}

void vmcmd_addi16(struct vm_process* process, union vm_dvar imm) {
    int16_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 2) || !vm_stack_pop_n(stack, (uint8_t*)&a, 2)) return;
    int16_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 2);
}

void vmcmd_addi32(struct vm_process* process, union vm_dvar imm) {
    int32_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 4) || !vm_stack_pop_n(stack, (uint8_t*)&a, 4)) return;
    int32_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 4);
}

void vmcmd_addi64(struct vm_process* process, union vm_dvar imm) {
    int64_t a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 8) || !vm_stack_pop_n(stack, (uint8_t*)&a, 8)) return;
    int64_t res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 8);
}

void vmcmd_addf32(struct vm_process* process, union vm_dvar imm) {
    float32 a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 4) || !vm_stack_pop_n(stack, (uint8_t*)&a, 4)) return;
    float32 res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 4);
}

void vmcmd_addf64(struct vm_process* process, union vm_dvar imm) {
    float64 a, b;
    vm_stack *stack = vm_process_get_stack(process);
    if (!vm_stack_pop_n(stack, (uint8_t*)&b, 8) || !vm_stack_pop_n(stack, (uint8_t*)&a, 8)) return;
    float64 res = a + b;
    vm_stack_push_n(stack, (uint8_t*)&res, 8);
}

