//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_IMM_H
#define SIMPLEOS_VM_IMM_H

enum vm_imm {
    vm_imm_none,

    vm_imm_u8,
    vm_imm_u16,
    vm_imm_u32,
    vm_imm_u64,

    vm_imm_i8,
    vm_imm_i16,
    vm_imm_i32,
    vm_imm_i64,

    vm_imm_f32,
    vm_imm_f64
};

#endif //SIMPLEOS_VM_IMM_H
