//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_STRING_H
#define SIMPLEOS_STRING_H

#include "types.h"
#include "lib/string/printf/printf.h"

uint64_t strlen(const char* input);
int strcmp(const char *first, const char *second);

char *stpcpy(char *output, const char *input);
char* strdup(const char* string, void* (*alloc)(uint64_t));

bool is_space(char c);

#endif //SIMPLEOS_STRING_H
