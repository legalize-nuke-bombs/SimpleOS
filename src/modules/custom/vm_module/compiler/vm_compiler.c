//
// Created by nikita on 07.12.2026.
//

#include "vm_compiler.h"
#include "../../../../lib/lexer.h"
#include "../../../../lib/limits.h"
#include "../commands/vm_commands.h"
#include "../../../../lib/string.h"
#include "../../../../lib/math.h"


static struct {

} vm_compiler;


void vm_compiler_create() {

}
void vm_compiler_destroy() {

}

static void vm_compiler_output_destroy(struct vm_compiler_output *output);
static uint64_t vm_compiler_find_command(const char *name, uint64_t len);
static bool vm_compiler_parse_imm(enum vm_imm_type type, const char *s, uint64_t len, union vm_dvar *out);
static uint64_t vm_compiler_count_lines(const char *text, const char *pos);
static struct vm_compiler_output vm_compiler_fail(struct vm_compiler_output *output, enum vm_compile_error code, uint64_t line, const char *details, uint64_t details_len);




struct vm_compiler_output vm_compiler_compile(const char* text) {
    struct vm_compiler_output output = {
        .ok = true,
        .program.calls = vm_calls_create()
    };

    struct lexer lex = { .cursor = text };

    while (true) {
        const struct token cmd_tok = lexer_next(&lex);
        if (cmd_tok.len == 0) break;

        const uint64_t cmd_idx = vm_compiler_find_command(cmd_tok.ptr, cmd_tok.len);
        if (cmd_idx == UINT64_MAX) {
            return vm_compiler_fail(&output, vm_compile_error_unknown_command, vm_compiler_count_lines(text, cmd_tok.ptr), cmd_tok.ptr, cmd_tok.len);
        }

        union vm_dvar imm = { 0 };
        const enum vm_imm_type expected = vm_commands[cmd_idx].expected_imm;

        if (expected != vm_imm_type_none) {
            const struct token arg_tok = lexer_next(&lex);
            if (arg_tok.len == 0 || !vm_compiler_parse_imm(expected, arg_tok.ptr, arg_tok.len, &imm)) {
                const struct token err_tok = arg_tok.len > 0 ? arg_tok : cmd_tok;
                return vm_compiler_fail(&output, vm_compile_error_invalid_imm, vm_compiler_count_lines(text, err_tok.ptr), err_tok.ptr, err_tok.len);
            }
        }

        if (!vm_calls_add(&output.program.calls, (struct vm_call){ .command = cmd_idx, .imm = imm })) {
            return vm_compiler_fail(&output, vm_compile_error_insufficient_memory, vm_compiler_count_lines(text, cmd_tok.ptr), NULL, 0);
        }
    }

    return output;
}




static void vm_compiler_output_destroy(struct vm_compiler_output *output) {
    vm_calls_destroy(&output->program.calls);
}

static uint64_t vm_compiler_find_command(const char *name, const uint64_t len) {
    for (uint64_t i = 0; i < vm_commands_num; i++) {
        if (parse_str_eq(name, len, vm_commands[i].name)) {
            return i;
        }
    }
    return UINT64_MAX;
}

static bool vm_compiler_parse_imm(const enum vm_imm_type type, const char *s, const uint64_t len, union vm_dvar *out) {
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

static uint64_t vm_compiler_count_lines(const char *text, const char *pos) {
    uint64_t line = 1;
    for (const char *p = text; p < pos; p++) {
        if (*p == '\n') line++;
    }
    return line;
}

static struct vm_compiler_output vm_compiler_fail(struct vm_compiler_output *output, const enum vm_compile_error code, const uint64_t line, const char *details, const uint64_t details_len) {
    vm_compiler_output_destroy(output);

    struct vm_compiler_output err = {
        .ok = false,
        .error.code = code
    };

    if (details && details_len > 0) {
        const uint32_t len = minu32(details_len, sizeof(err.error.details) - 1);
        snprintf(err.error.details, sizeof(err.error.details), "line %llu: %.*s", line, (int)len, details);
    }
    else {
        snprintf(err.error.details, sizeof(err.error.details), "line %llu", line);
    }

    return err;
}
