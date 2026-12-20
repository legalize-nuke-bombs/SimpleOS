//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_SHARED_STRING_H
#define SIMPLEOS_SHARED_STRING_H

#include "types.h"
#include "string/printf/printf.h"

uint64_t strlen(const char* input);

int strcmp(const char *first, const char *second);
int strcmp_case_soft(const char *first, const char *second);

char *stpcpy(char *output, const char *input);
char* strdup(const char* string, void* (*alloc)(uint64_t));

bool is_space(char c);
char to_lower(char c);

#endif //SIMPLEOS_SHARED_STRING_H
