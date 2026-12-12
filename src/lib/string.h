//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_STRING_H
#define SIMPLEOS_STRING_H

#include "types.h"

#include "string/printf/printf.h"

uint64_t strlen(const char* input);

char *stpcpy(char *output, const char *input);

#endif //SIMPLEOS_STRING_H
