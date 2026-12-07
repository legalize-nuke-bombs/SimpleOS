//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_IMM_H
#define SIMPLEOS_VM_IMM_H

enum vm_imm_type {
    vm_imm_type_none,

    vm_imm_type_u8,
    vm_imm_type_u16,
    vm_imm_type_u32,
    vm_imm_type_u64,

    vm_imm_type_i8,
    vm_imm_type_i16,
    vm_imm_type_i32,
    vm_imm_type_i64,

    vm_imm_type_f32,
    vm_imm_type_f64
};

#endif //SIMPLEOS_VM_IMM_H
