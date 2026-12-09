//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_STRING_H
#define SIMPLEOS_STRING_H

#include "types.h"

uint64_t strlen(const char* input);

char *stpcpy(char *output, const char *input);

uint64_t snprintf(char* buf, uint64_t size, const char* fmt, ...);

#endif //SIMPLEOS_STRING_H
