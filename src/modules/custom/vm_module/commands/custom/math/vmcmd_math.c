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
            !vm_stack_pop_n(stack, (uint8_t*)&a, sizeof(TYPE))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption); \
            return; \
        } \
        TYPE res = a OP b; \
        if (!vm_stack_push_n(stack, (uint8_t*)&res, sizeof(TYPE))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow); \
            return; \
        } \
    }

#define DEFINE_DIVOP(NAME, TYPE, OP) \
    void vmcmd_##NAME(struct vm_process* process, const union vm_dvar imm) { \
        (void)imm; \
        TYPE a, b; \
        vm_stack *stack = vm_process_get_stack(process); \
        if (!vm_stack_pop_n(stack, (uint8_t*)&b, sizeof(TYPE)) || \
            !vm_stack_pop_n(stack, (uint8_t*)&a, sizeof(TYPE))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption); \
            return; \
        } \
        if (b == 0) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_div0); \
            return; \
        } \
        if ((TYPE)-1 < 0 && b == (TYPE)-1 && a == (TYPE)((uint64_t)1 << (sizeof(TYPE) * 8 - 1))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_div_overflow); \
            return; \
        } \
        TYPE res = a OP b; \
        if (!vm_stack_push_n(stack, (uint8_t*)&res, sizeof(TYPE))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow); \
            return; \
        } \
    }


#define DEFINE_CMPOP(NAME, TYPE, OP) \
    void vmcmd_##NAME(struct vm_process* process, const union vm_dvar imm) { \
        (void)imm; \
        TYPE a, b; \
        vm_stack *stack = vm_process_get_stack(process); \
        if (!vm_stack_pop_n(stack, (uint8_t*)&b, sizeof(TYPE)) || \
            !vm_stack_pop_n(stack, (uint8_t*)&a, sizeof(TYPE))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_corruption); \
            return; \
        } \
        uint8_t res = (a OP b) ? 1 : 0; \
        if (!vm_stack_push_n(stack, &res, sizeof(uint8_t))) { \
            vm_process_raise_runtime_error(process, vm_runtime_error_stack_overflow); \
            return; \
        } \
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




DEFINE_DIVOP(divu8,  uint8_t,  /)
DEFINE_DIVOP(divu16, uint16_t, /)
DEFINE_DIVOP(divu32, uint32_t, /)
DEFINE_DIVOP(divu64, uint64_t, /)

DEFINE_DIVOP(divi8,  int8_t,  /)
DEFINE_DIVOP(divi16, int16_t,  /)
DEFINE_DIVOP(divi32, int32_t,  /)
DEFINE_DIVOP(divi64, int64_t,  /)

DEFINE_BINOP(divf32, float32,  /)
DEFINE_BINOP(divf64, float64,  /)



DEFINE_DIVOP(modu8, uint8_t,   %)
DEFINE_DIVOP(modu16, uint16_t, %)
DEFINE_DIVOP(modu32, uint32_t, %)
DEFINE_DIVOP(modu64, uint64_t, %)

DEFINE_DIVOP(modi8,  int8_t,   %)
DEFINE_DIVOP(modi16, int16_t,  %)
DEFINE_DIVOP(modi32, int32_t,  %)
DEFINE_DIVOP(modi64, int64_t,  %)





DEFINE_CMPOP(ltu8,  uint8_t,  <)
DEFINE_CMPOP(ltu16, uint16_t, <)
DEFINE_CMPOP(ltu32, uint32_t, <)
DEFINE_CMPOP(ltu64, uint64_t, <)

DEFINE_CMPOP(lti8,  int8_t,   <)
DEFINE_CMPOP(lti16, int16_t,  <)
DEFINE_CMPOP(lti32, int32_t,  <)
DEFINE_CMPOP(lti64, int64_t,  <)

DEFINE_CMPOP(ltf32, float32,  <)
DEFINE_CMPOP(ltf64, float64,  <)




DEFINE_CMPOP(leu8,  uint8_t,  <=)
DEFINE_CMPOP(leu16, uint16_t, <=)
DEFINE_CMPOP(leu32, uint32_t, <=)
DEFINE_CMPOP(leu64, uint64_t, <=)

DEFINE_CMPOP(lei8,  int8_t,   <=)
DEFINE_CMPOP(lei16, int16_t,  <=)
DEFINE_CMPOP(lei32, int32_t,  <=)
DEFINE_CMPOP(lei64, int64_t,  <=)

DEFINE_CMPOP(lef32, float32,  <=)
DEFINE_CMPOP(lef64, float64,  <=)




DEFINE_CMPOP(gtu8,  uint8_t,  >)
DEFINE_CMPOP(gtu16, uint16_t, >)
DEFINE_CMPOP(gtu32, uint32_t, >)
DEFINE_CMPOP(gtu64, uint64_t, >)

DEFINE_CMPOP(gti8,  int8_t,   >)
DEFINE_CMPOP(gti16, int16_t,  >)
DEFINE_CMPOP(gti32, int32_t,  >)
DEFINE_CMPOP(gti64, int64_t,  >)

DEFINE_CMPOP(gtf32, float32,  >)
DEFINE_CMPOP(gtf64, float64,  >)




DEFINE_CMPOP(geu8,  uint8_t,  >=)
DEFINE_CMPOP(geu16, uint16_t, >=)
DEFINE_CMPOP(geu32, uint32_t, >=)
DEFINE_CMPOP(geu64, uint64_t, >=)

DEFINE_CMPOP(gei8,  int8_t,   >=)
DEFINE_CMPOP(gei16, int16_t,  >=)
DEFINE_CMPOP(gei32, int32_t,  >=)
DEFINE_CMPOP(gei64, int64_t,  >=)

DEFINE_CMPOP(gef32, float32,  >=)
DEFINE_CMPOP(gef64, float64,  >=)




DEFINE_CMPOP(equ8,  uint8_t,  ==)
DEFINE_CMPOP(equ16, uint16_t, ==)
DEFINE_CMPOP(equ32, uint32_t, ==)
DEFINE_CMPOP(equ64, uint64_t, ==)

DEFINE_CMPOP(eqi8,  int8_t,   ==)
DEFINE_CMPOP(eqi16, int16_t,  ==)
DEFINE_CMPOP(eqi32, int32_t,  ==)
DEFINE_CMPOP(eqi64, int64_t,  ==)

DEFINE_CMPOP(eqf32, float32,  ==)
DEFINE_CMPOP(eqf64, float64,  ==)




DEFINE_CMPOP(neu8,  uint8_t,  !=)
DEFINE_CMPOP(neu16, uint16_t, !=)
DEFINE_CMPOP(neu32, uint32_t, !=)
DEFINE_CMPOP(neu64, uint64_t, !=)

DEFINE_CMPOP(nei8,  int8_t,   !=)
DEFINE_CMPOP(nei16, int16_t,  !=)
DEFINE_CMPOP(nei32, int32_t,  !=)
DEFINE_CMPOP(nei64, int64_t,  !=)

DEFINE_CMPOP(nef32, float32,  !=)
DEFINE_CMPOP(nef64, float64,  !=)


