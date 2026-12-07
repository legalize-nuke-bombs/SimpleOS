//
// Created by nikita on 07.12.2026.
//

#include "vm_script.h"
#include "../../../../lib/lexer.h"
#include "../../../../lib/limits.h"
#include "../commands/vm_imm_type.h"
#include "../commands/vm_commands.h"
#include "../../../../lib/string.h"

static uint64_t find_command(const char *name, const uint64_t len) {
    for (uint64_t i = 0; i < VM_COMMANDS_NUM; i++) {
        if (parse_str_eq(name, len, vm_commands[i].name)) {
            return i;
        }
    }
    return UINT64_MAX;
}

static bool parse_imm(const enum vm_imm_type type, const char *s, const uint64_t len, union vm_dvar *out) {
    uint64_t u = 0;
    int64_t i = 0;
    float64 f = 0.0;

    switch (type) {
        case vm_imm_type_u8:  if (!parse_u64(s, len, &u) || u > UINT8_MAX) return false;  out->u8  = (uint8_t)u;  return true;
        case vm_imm_type_u16: if (!parse_u64(s, len, &u) || u > UINT16_MAX) return false; out->u16 = (uint16_t)u; return true;
        case vm_imm_type_u32: if (!parse_u64(s, len, &u) || u > UINT32_MAX) return false; out->u32 = (uint32_t)u; return true;
        case vm_imm_type_u64: if (!parse_u64(s, len, &u)) return false;                   out->u64 = u;           return true;

        case vm_imm_type_i8:  if (!parse_i64(s, len, &i) || i < INT8_MIN  || i > INT8_MAX)  return false; out->i8  = (int8_t)i;  return true;
        case vm_imm_type_i16: if (!parse_i64(s, len, &i) || i < INT16_MIN || i > INT16_MAX) return false; out->i16 = (int16_t)i; return true;
        case vm_imm_type_i32: if (!parse_i64(s, len, &i) || i < INT32_MIN || i > INT32_MAX) return false; out->i32 = (int32_t)i; return true;
        case vm_imm_type_i64: if (!parse_i64(s, len, &i)) return false;                                   out->i64 = i;          return true;

        case vm_imm_type_f32: if (!parse_f64(s, len, &f)) return false; out->f32 = (float32)f; return true;
        case vm_imm_type_f64: if (!parse_f64(s, len, &f)) return false; out->f64 = f;          return true;

        default: return false;
    }
}


struct vm_script_compile_output vm_script_create(const char *text) {
    vm_calls calls = vm_calls_create();
    struct lexer lex = { .cursor = text };

    while (true) {
        const struct token cmd_tok = lexer_next(&lex);
        if (cmd_tok.len == 0) break;

        const uint64_t cmd_idx = find_command(cmd_tok.ptr, cmd_tok.len);
        if (cmd_idx == UINT64_MAX) {
            vm_calls_destroy(&calls);
            return (struct vm_script_compile_output){ .ok = false, .error = vm_compile_error_unknown_command };
        }

        union vm_dvar imm = { 0 };
        const enum vm_imm_type expected = vm_commands[cmd_idx].expected_imm;

        if (expected != vm_imm_type_none) {
            const struct token arg_tok = lexer_next(&lex);
            if (arg_tok.len == 0 || !parse_imm(expected, arg_tok.ptr, arg_tok.len, &imm)) {
                vm_calls_destroy(&calls);
                return (struct vm_script_compile_output){ .ok = false, .error = vm_compile_error_invalid_imm };
            }
        }

        if (!vm_calls_add(&calls, (struct vm_call){ .command = cmd_idx, .imm = imm })) {
            vm_calls_destroy(&calls);
            return (struct vm_script_compile_output){ .ok = false, .error = vm_compile_error_insufficient_memory };
        }
    }

    return (struct vm_script_compile_output){
        .ok = true,
        .script = { .calls = calls, .stack = vm_stack_create() }
    };
}

void vm_script_destroy(struct vm_script *this) {
    vm_calls_destroy(&this->calls);
    vm_stack_destroy(&this->stack);
}

vm_stack* vm_script_get_stack(struct vm_script *this) {
    return &this->stack;
}

bool vm_script_tick(struct vm_script *this) {
    if (this->current_call >= vm_calls_count(&this->calls)) {
        return false;
    }
    const struct vm_call *call = vm_calls_get(&this->calls, this->current_call);
    const struct vm_command cmd = vm_commands[call->command];
    const union vm_dvar imm = call->imm;
    cmd.execute(this, imm);
    this->current_call++;
    return true;
}