//
// Created by nikita on 06.12.2026.
//

#include "string.h"
#include "memory.h"

uint64_t strlen(const char* input) {
    if (input == NULL) return 0;
    const char* s = input;
    while (*s) s++;
    return (uint64_t)(s - input);
}
uint64_t strlen16(const char16_t* input) {
    if (input == NULL) return 0;
    const char16_t* s = input;
    while (*s) s++;
    return (uint64_t)(s - input);
}

char* strdup(const char *input) {
    if (input == NULL) return NULL;
    const uint64_t len = strlen(input) + 1;
    char *copy = malloc(len);
    if (copy) memcpy(copy, input, len);
    return copy;
}
char16_t* strdup16(const char16_t *input) {
    if (input == NULL) return NULL;
    const uint64_t bytes = (strlen16(input) + 1) * sizeof(char16_t);
    char16_t *copy = malloc(bytes);
    if (copy) memcpy(copy, input, bytes);
    return copy;
}