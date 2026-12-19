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




int memcmp(const void *first, const void *second, const uint64_t count) {
    const uint8_t *a = first;
    const uint8_t *b = second;
    for (uint64_t i = 0; i < count; i++) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
    }
    return 0;
}

int strcmp(const char *first, const char *second) {
    while (*first != '\0' && *first == *second) {
        first++;
        second++;
    }
    const uint8_t a = (uint8_t)*first;
    const uint8_t b = (uint8_t)*second;
    return a == b ? 0 : (a < b ? -1 : 1);
}



char *stpcpy(char *output, const char *input) {
    while ((*output = *input) != '\0') {
        output++;
        input++;
    }
    return output;
}