//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_push.h"

static void vmcmd_push(struct vm_process* process, const void* data, const uint64_t size) {
    if (!vm_stack_push_n(vm_process_get_stack(process), data, size)) {
        vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow);
        return;
    }
}

void vmcmd_pushu8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_push(process, &imm.u8, 1); }
void vmcmd_pushu16(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.u16, 2); }
void vmcmd_pushu32(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.u32, 4); }
void vmcmd_pushu64(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.u64, 8); }

void vmcmd_pushi8(struct vm_process* process, const union vm_dvar imm)  { vmcmd_push(process, &imm.i8, 1); }
void vmcmd_pushi16(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.i16, 2); }
void vmcmd_pushi32(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.i32, 4); }
void vmcmd_pushi64(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.i64, 8); }

void vmcmd_pushf32(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.f32, 4); }
void vmcmd_pushf64(struct vm_process* process, const union vm_dvar imm) { vmcmd_push(process, &imm.f64, 8); }
