//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_STRING_H
#define SIMPLEOS_STRING_H

#include "types.h"

uint64_t strlen(const char* input);
uint64_t strlen16(const char16_t* input);

char* strdup(const char *input);
char16_t* strdup16(const char16_t *input);

void string_from_uint64_t(uint64_t input, char* output);

bool parse_str_eq(const char *slice, uint64_t len, const char *cstr);
bool parse_u64(const char *s, uint64_t len, uint64_t *out);
bool parse_i64(const char *s, uint64_t len, int64_t *out);
bool parse_f64(const char *s, uint64_t len, float64 *out);

#endif //SIMPLEOS_STRING_H
