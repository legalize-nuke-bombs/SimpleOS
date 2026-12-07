//
// Created by nikita on 07.12.2026.
//

#include "vm_commands.h"
#include "custom/vmcmd_push.h"
#include "custom/vmcmd_add.h"
#include "custom/vmcmd_jump.h"
#include "custom/vmcmd_sysinfo.h"


const struct vm_command vm_commands[VM_COMMANDS_NUM] = {
    {
        .name = "pushu8",
        .execute = vmcmd_pushu8,
        .expected_imm = vm_imm_type_u8
    },
    {
        .name = "pushu16",
        .execute = vmcmd_pushu16,
        .expected_imm = vm_imm_type_u16
    },
    {
        .name = "pushu32",
        .execute = vmcmd_pushu32,
        .expected_imm = vm_imm_type_u32
    },
    {
        .name = "pushu64",
        .execute = vmcmd_pushu64,
        .expected_imm = vm_imm_type_u64
    },
    {
        .name = "pushi8",
        .execute = vmcmd_pushi8,
        .expected_imm = vm_imm_type_i8
    },
    {
        .name = "pushi16",
        .execute = vmcmd_pushi16,
        .expected_imm = vm_imm_type_i16
    },
    {
        .name = "pushi32",
        .execute = vmcmd_pushi32,
        .expected_imm = vm_imm_type_i32
    },
    {
        .name = "pushi64",
        .execute = vmcmd_pushi64,
        .expected_imm = vm_imm_type_i64
    },
    {
        .name = "pushf32",
        .execute = vmcmd_pushf32,
        .expected_imm = vm_imm_type_f32
    },
    {
        .name = "pushf64",
        .execute = vmcmd_pushf64,
        .expected_imm = vm_imm_type_f64
    },




    {
        .name = "addu8",
        .execute = vmcmd_addu8,
    },
    {
        .name = "addu16",
        .execute = vmcmd_addu16,
    },
    {
        .name = "addu32",
        .execute = vmcmd_addu32,
    },
    {
        .name = "addu64",
        .execute = vmcmd_addu64,
    },
    {
        .name = "addi8",
        .execute = vmcmd_addi8,
    },
    {
        .name = "addi16",
        .execute = vmcmd_addi16,
    },
    {
        .name = "addi32",
        .execute = vmcmd_addi32,
    },
    {
        .name = "addi64",
        .execute = vmcmd_addi64,
    },
    {
        .name = "addf32",
        .execute = vmcmd_addf32,
    },
    {
        .name = "addf64",
        .execute = vmcmd_addf64
    },



    {
        .name = "jump",
        .execute = vmcmd_jump,
        .expected_imm = vm_imm_type_u64
    },



    {
        .name = "sysinfo_allocations",
        .execute = vmcmd_sysinfo_allocations,
    },
    {
        .name = "sysinfo_frees",
        .execute = vmcmd_sysinfo_frees
    },
    {
        .name = "sysinfo_active_allocations",
        .execute = vmcmd_sysinfo_active_allocations
    }
};
