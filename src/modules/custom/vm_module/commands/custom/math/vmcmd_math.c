//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_math.h"


#define DEFINE_BINOP(NAME, TYPE, OP) \
    void vmcmd_##NAME(struct vm_process* process, const union vm_dvar imm) { \
        (void)imm; \
        TYPE a, b; \
        vm_stack *stack = vm_process_get_stack(process); \
        if (!vm_stack_pop_n(stack, (uint8_t*)&b, sizeof(TYPE)) || \
            !vm_stack_pop_n(stack, (uint8_t*)&a, sizeof(TYPE))) return; \
        TYPE res = a OP b; \
        vm_stack_push_n(stack, (uint8_t*)&res, sizeof(TYPE)); \
    }



DEFINE_BINOP(addu8,  uint8_t,  +)
DEFINE_BINOP(addu16, uint16_t, +)
DEFINE_BINOP(addu32, uint32_t, +)
DEFINE_BINOP(addu64, uint64_t, +)

DEFINE_BINOP(addi8,  int8_t,   +)
DEFINE_BINOP(addi16, int16_t,  +)
DEFINE_BINOP(addi32, int32_t,  +)
DEFINE_BINOP(addi64, int64_t,  +)

DEFINE_BINOP(addf32, float32,  +)
DEFINE_BINOP(addf64, float64,  +)




DEFINE_BINOP(subu8,  uint8_t,  -)
DEFINE_BINOP(subu16, uint16_t, -)
DEFINE_BINOP(subu32, uint32_t, -)
DEFINE_BINOP(subu64, uint64_t, -)

DEFINE_BINOP(subi8,  int8_t,   -)
DEFINE_BINOP(subi16, int16_t,  -)
DEFINE_BINOP(subi32, int32_t,  -)
DEFINE_BINOP(subi64, int64_t,  -)

DEFINE_BINOP(subf32, float32,  -)
DEFINE_BINOP(subf64, float64,  -)




DEFINE_BINOP(mulu8,  uint8_t,  *)
DEFINE_BINOP(mulu16, uint16_t, *)
DEFINE_BINOP(mulu32, uint32_t, *)
DEFINE_BINOP(mulu64, uint64_t, *)

DEFINE_BINOP(muli8,  int8_t,   *)
DEFINE_BINOP(muli16, int16_t,  *)
DEFINE_BINOP(muli32, int32_t,  *)
DEFINE_BINOP(muli64, int64_t,  *)

DEFINE_BINOP(mulf32, float32,  *)
DEFINE_BINOP(mulf64, float64,  *)


