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
#include "custom/sys/vmcmd_sysspecial.h"
#include "custom/sys/vmcmd_sysprint.h"


#define VMCMD(NAME, COST)               { .name = #NAME, .cost = COST, .execute = vmcmd_##NAME }
#define VMCMD_IMM(NAME, COST, IMM_TYPE) { .name = #NAME, .cost = COST, .execute = vmcmd_##NAME, .expected_imm = vm_imm_type_##IMM_TYPE }

/*
 * TODO
 * Some commands, for example `syscrash`, `sysexit`, etc, probably should not be available for not-root user
 *
 */

const struct vm_command vm_commands[] = {
    VMCMD_IMM(pushu8,  1, u8),
    VMCMD_IMM(pushu16, 1, u16),
    VMCMD_IMM(pushu32, 1, u32),
    VMCMD_IMM(pushu64, 1, u64),
    VMCMD_IMM(pushi8,  1, i8),
    VMCMD_IMM(pushi16, 1, i16),
    VMCMD_IMM(pushi32, 1, i32),
    VMCMD_IMM(pushi64, 1, i64),
    VMCMD_IMM(pushf32, 1, f32),
    VMCMD_IMM(pushf64, 1, f64),

    VMCMD(pop8, 1),VMCMD(pop16, 1),VMCMD(pop32, 1),VMCMD(pop64, 1),

    VMCMD_IMM(j,     1, u64),
    VMCMD_IMM(jz8,   1, u64),
    VMCMD_IMM(jz16,  1, u64),
    VMCMD_IMM(jz32,  1, u64),
    VMCMD_IMM(jz64,  1, u64),
    VMCMD_IMM(jnz8,  1, u64),
    VMCMD_IMM(jnz16, 1, u64),
    VMCMD_IMM(jnz32, 1, u64),
    VMCMD_IMM(jnz64, 1, u64),

    VMCMD(addu8, 1),  VMCMD(addu16, 1), VMCMD(addu32, 1), VMCMD(addu64, 1),
    VMCMD(addi8, 1),  VMCMD(addi16, 1), VMCMD(addi32, 1), VMCMD(addi64, 1),
    VMCMD(addf32, 1), VMCMD(addf64, 1),

    VMCMD(subu8, 1),  VMCMD(subu16, 1), VMCMD(subu32, 1), VMCMD(subu64, 1),
    VMCMD(subi8, 1),  VMCMD(subi16, 1), VMCMD(subi32, 1), VMCMD(subi64, 1),
    VMCMD(subf32, 1), VMCMD(subf64, 1),

    VMCMD(mulu8, 2),  VMCMD(mulu16, 2), VMCMD(mulu32, 2), VMCMD(mulu64, 2),
    VMCMD(muli8, 2),  VMCMD(muli16, 2), VMCMD(muli32, 2), VMCMD(muli64, 2),
    VMCMD(mulf32, 2), VMCMD(mulf64, 2),

    VMCMD(divu8, 4),  VMCMD(divu16, 4), VMCMD(divu32, 4), VMCMD(divu64, 4),
    VMCMD(divi8, 4),  VMCMD(divi16, 4), VMCMD(divi32, 4), VMCMD(divi64, 4),
    VMCMD(divf32, 4), VMCMD(divf64, 4),

    VMCMD(modu8, 4),  VMCMD(modu16, 4), VMCMD(modu32, 4), VMCMD(modu64, 4),
    VMCMD(modi8, 4),  VMCMD(modi16, 4), VMCMD(modi32, 4), VMCMD(modi64, 4),

    VMCMD(ltu8, 1),  VMCMD(ltu16, 1), VMCMD(ltu32, 1), VMCMD(ltu64, 1),
    VMCMD(lti8, 1),  VMCMD(lti16, 1), VMCMD(lti32, 1), VMCMD(lti64, 1),
    VMCMD(ltf32, 1), VMCMD(ltf64, 1),

    VMCMD(leu8, 1),  VMCMD(leu16, 1), VMCMD(leu32, 1), VMCMD(leu64, 1),
    VMCMD(lei8, 1),  VMCMD(lei16, 1), VMCMD(lei32, 1), VMCMD(lei64, 1),
    VMCMD(lef32, 1), VMCMD(lef64, 1),

    VMCMD(gtu8, 1),  VMCMD(gtu16, 1), VMCMD(gtu32, 1), VMCMD(gtu64, 1),
    VMCMD(gti8, 1),  VMCMD(gti16, 1), VMCMD(gti32, 1), VMCMD(gti64, 1),
    VMCMD(gtf32, 1), VMCMD(gtf64, 1),

    VMCMD(geu8, 1),  VMCMD(geu16, 1), VMCMD(geu32, 1), VMCMD(geu64, 1),
    VMCMD(gei8, 1),  VMCMD(gei16, 1), VMCMD(gei32, 1), VMCMD(gei64, 1),
    VMCMD(gef32, 1), VMCMD(gef64, 1),

    VMCMD(equ8, 1),  VMCMD(equ16, 1), VMCMD(equ32, 1), VMCMD(equ64, 1),
    VMCMD(eqi8, 1),  VMCMD(eqi16, 1), VMCMD(eqi32, 1), VMCMD(eqi64, 1),
    VMCMD(eqf32, 1), VMCMD(eqf64, 1),

    VMCMD(neu8, 1),  VMCMD(neu16, 1), VMCMD(neu32, 1), VMCMD(neu64, 1),
    VMCMD(nei8, 1),  VMCMD(nei16, 1), VMCMD(nei32, 1), VMCMD(nei64, 1),
    VMCMD(nef32, 1), VMCMD(nef64, 1),

    VMCMD(load8, 1),
    VMCMD(load16, 1),
    VMCMD(load32, 1),
    VMCMD(load64, 1),

    VMCMD(store8, 1),
    VMCMD(store16, 1),
    VMCMD(store32, 1),
    VMCMD(store64, 1),

    VMCMD(srandu64, 128), VMCMD(srandi64, 128),

    VMCMD(sysinfo_allocations, 1),VMCMD(sysinfo_frees, 1),VMCMD(sysinfo_active_allocations, 1),
    VMCMD(syscrash, 1), VMCMD(sysexit, 1),
    VMCMD(sysprint8, 128), VMCMD(sysflush, 1024 * 1024)
};

const uint64_t vm_commands_num = sizeof(vm_commands) / sizeof(vm_commands[0]);
