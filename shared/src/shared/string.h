//
// Created by nikita on 06.12.2026.
//

#pragma once

#include "types.h"
#include "string/printf/printf.h"

uint64_t strlen(const char *input);
char *strchr(const char *input, int ch);

int strcmp(const char *first, const char *second);
int strcmp_case_soft(const char *first, const char *second);

char *stpcpy(char *output, const char *input);
char *strdup(const char *string, void *(*alloc)(uint64_t));
bool string_parse_u64(const char *begin, const char *end, int32_t base, uint64_t *output);

bool string16_from_ascii(const char *input, char16_t *output, uint64_t capacity);
bool string16_to_ascii(const char16_t *input, char *output, uint64_t capacity);
bool string16_equals_ascii(const char16_t *input, const char *ascii);

bool is_space(char c);
char to_lower(char c);
const char *string_next_word(const char **input, const char *separators, uint64_t *word_size);
