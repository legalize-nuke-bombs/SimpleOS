//
// Created by nikita on 06.12.2026.
//

#include "string.h"
#include "memory.h"
#include "limits.h"
#include <stdarg.h>

uint64_t strlen(const char* input) {
    if (input == NULL) return 0;
    const char* s = input;
    while (*s) s++;
    return (uint64_t)(s - input);
}




char *stpcpy(char *output, const char *input) {
    while ((*output = *input) != '\0') {
        output++;
        input++;
    }
    return output;
}