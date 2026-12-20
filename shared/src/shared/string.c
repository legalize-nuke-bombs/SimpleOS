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





int strcmp(const char *first, const char *second) {
    while (*first != '\0' && *first == *second) {
        first++;
        second++;
    }
    const uint8_t a = (uint8_t)*first;
    const uint8_t b = (uint8_t)*second;
    return a == b ? 0 : (a < b ? -1 : 1);
}
int strcmp_case_soft(const char *first, const char *second) {
    while (*first != '\0' && *second != '\0') {
        const unsigned char c1 = (unsigned char)to_lower(*first);
        const unsigned char c2 = (unsigned char)to_lower(*second);
        if (c1 != c2) {
            return (int)c1 - (int)c2;
        }
        first++;
        second++;
    }
    return (int)(unsigned char)to_lower(*first) - (int)(unsigned char)to_lower(*second);
}



char *stpcpy(char *output, const char *input) {
    while ((*output = *input) != '\0') {
        output++;
        input++;
    }
    return output;
}
char* strdup(const char* string, void* (*alloc)(uint64_t)) {
    if (!string || !alloc) {
        return NULL;
    }
    const uint64_t total_size = strlen(string) + 1;
    char* copy = alloc(total_size);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, string, total_size);
    return copy;
}

bool is_space(const char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
char to_lower(const char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}