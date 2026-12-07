//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_push.h"


void vmcmd_pushu8(struct vm_process* process, union vm_dvar imm)  { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.u8, 1); }
void vmcmd_pushu16(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.u16, 2); }
void vmcmd_pushu32(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.u32, 4); }
void vmcmd_pushu64(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.u64, 8); }

void vmcmd_pushi8(struct vm_process* process, union vm_dvar imm)  { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.i8, 1); }
void vmcmd_pushi16(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.i16, 2); }
void vmcmd_pushi32(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.i32, 4); }
void vmcmd_pushi64(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.i64, 8); }

void vmcmd_pushf32(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.f32, 4); }
void vmcmd_pushf64(struct vm_process* process, union vm_dvar imm) { vm_stack_push_n(vm_process_get_stack(process), (uint8_t*)&imm.f64, 8); }
