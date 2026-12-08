//
// Created by nikita on 07.12.2026.
//

#include "vm_commands.h"
#include "custom/core/vmcmd_push.h"
#include "custom/math/vmcmd_math.h"
#include "custom/branching/vmcmd_j.h"
#include "custom/core/vmcmd_pop.h"
#include "custom/memory/vmcmd_load.h"
#include "custom/memory/vmcmd_store.h"
#include "custom/sys/vmcmd_sysinfo.h"
#include "custom/rand/vmcmd_rand.h"


#define VMCMD(NAME)               { .name = #NAME, .execute = vmcmd_##NAME }
#define VMCMD_IMM(NAME, IMM_TYPE) { .name = #NAME, .execute = vmcmd_##NAME, .expected_imm = vm_imm_type_##IMM_TYPE }


const struct vm_command vm_commands[] = {
    VMCMD_IMM(pushu8,  u8),
    VMCMD_IMM(pushu16, u16),
    VMCMD_IMM(pushu32, u32),
    VMCMD_IMM(pushu64, u64),
    VMCMD_IMM(pushi8,  i8),
    VMCMD_IMM(pushi16, i16),
    VMCMD_IMM(pushi32, i32),
    VMCMD_IMM(pushi64, i64),
    VMCMD_IMM(pushf32, f32),
    VMCMD_IMM(pushf64, f64),

    VMCMD(pop8),
    VMCMD(pop16),
    VMCMD(pop32),
    VMCMD(pop64),

    VMCMD_IMM(j,     u64),
    VMCMD_IMM(jz8,   u64),
    VMCMD_IMM(jz16,  u64),
    VMCMD_IMM(jz32,  u64),
    VMCMD_IMM(jz64,  u64),
    VMCMD_IMM(jnz8,  u64),
    VMCMD_IMM(jnz16, u64),
    VMCMD_IMM(jnz32, u64),
    VMCMD_IMM(jnz64, u64),

    VMCMD(addu8),  VMCMD(addu16), VMCMD(addu32), VMCMD(addu64),
    VMCMD(addi8),  VMCMD(addi16), VMCMD(addi32), VMCMD(addi64),
    VMCMD(addf32), VMCMD(addf64),

    VMCMD(subu8),  VMCMD(subu16), VMCMD(subu32), VMCMD(subu64),
    VMCMD(subi8),  VMCMD(subi16), VMCMD(subi32), VMCMD(subi64),
    VMCMD(subf32), VMCMD(subf64),

    VMCMD(mulu8),  VMCMD(mulu16), VMCMD(mulu32), VMCMD(mulu64),
    VMCMD(muli8),  VMCMD(muli16), VMCMD(muli32), VMCMD(muli64),
    VMCMD(mulf32), VMCMD(mulf64),

    VMCMD(divu8),  VMCMD(divu16), VMCMD(divu32), VMCMD(divu64),
    VMCMD(divi8),  VMCMD(divi16), VMCMD(divi32), VMCMD(divi64),
    VMCMD(divf32), VMCMD(divf64),

    VMCMD(modu8),  VMCMD(modu16), VMCMD(modu32), VMCMD(modu64),
    VMCMD(modi8),  VMCMD(modi16), VMCMD(modi32), VMCMD(modi64),

    VMCMD_IMM(load8,   u64),
    VMCMD_IMM(load16,  u64),
    VMCMD_IMM(load32,  u64),
    VMCMD_IMM(load64,  u64),

    VMCMD_IMM(store8,  u64),
    VMCMD_IMM(store16, u64),
    VMCMD_IMM(store32, u64),
    VMCMD_IMM(store64, u64),
    
    VMCMD(srandu64), VMCMD(srandi64),

    VMCMD(sysinfo_allocations),
    VMCMD(sysinfo_frees),
    VMCMD(sysinfo_active_allocations),
};

const uint64_t vm_commands_num = sizeof(vm_commands) / sizeof(vm_commands[0]);
