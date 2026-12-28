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

char *strchr(const char *input, const int ch) {
    while (*input != '\0') {
        if (*input == (char)ch) {
            return (char *)input;
        }
        input++;
    }
    return ch == '\0' ? (char *)input : NULL;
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

static uint32_t strtoull_digit(char c);

unsigned long long strtoull(const char *input, char **end, const int base) {
    if (base != 0 && (base < 2 || base > 36)) {
        if (end != NULL) *end = (char *)input;
        return 0;
    }

    const char *current = input;
    while (is_space(*current)) current++;

    bool negative = false;
    if (*current == '+' || *current == '-') {
        negative = *current == '-';
        current++;
    }

    int actual_base = base;
    if ((actual_base == 0 || actual_base == 16) && current[0] == '0' &&
        to_lower(current[1]) == 'x' && strtoull_digit(current[2]) < 16) {
        actual_base = 16;
        current += 2;
    }
    else if (actual_base == 0) {
        actual_base = current[0] == '0' ? 8 : 10;
    }

    const char *digits = current;
    uint64_t value = 0;
    bool overflow = false;
    while (true) {
        const uint32_t digit = strtoull_digit(*current);
        if (digit >= (uint32_t)actual_base) break;

        if (!overflow) {
            if (value > (UINT64_MAX - digit) / (uint32_t)actual_base) {
                value = UINT64_MAX;
                overflow = true;
            }
            else {
                value = value * (uint32_t)actual_base + digit;
            }
        }
        current++;
    }

    if (current == digits) {
        if (end != NULL) *end = (char *)input;
        return 0;
    }
    if (end != NULL) *end = (char *)current;
    if (negative && !overflow) return 0 - value;
    return value;
}


bool is_space(const char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
char to_lower(const char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}


static uint32_t strtoull_digit(const char c) {
    const char lowered = to_lower(c);
    if (lowered >= '0' && lowered <= '9') return (uint32_t)(lowered - '0');
    if (lowered >= 'a' && lowered <= 'z') return (uint32_t)(lowered - 'a') + 10;
    return UINT32_MAX;
}


bool string16_from_ascii(const char *input, char16_t *output, const uint64_t capacity) {
    if (input == NULL || output == NULL || capacity == 0) {
        return false;
    }
    for (uint64_t i = 0; i < capacity; i++) {
        const uint8_t c = (uint8_t)input[i];
        if (c > 127) {
            return false;
        }
        output[i] = (char16_t)c;
        if (c == '\0') {
            return true;
        }
    }
    output[capacity - 1] = u'\0';
    return false;
}

bool string16_to_ascii(const char16_t *input, char *output, const uint64_t capacity) {
    if (input == NULL || output == NULL || capacity == 0) {
        return false;
    }
    for (uint64_t i = 0; i < capacity; i++) {
        const char16_t c = input[i];
        if (c > 127) {
            return false;
        }
        output[i] = (char)c;
        if (c == u'\0') {
            return true;
        }
    }
    output[capacity - 1] = '\0';
    return false;
}

bool string16_equals_ascii(const char16_t *input, const char *ascii) {
    if (input == NULL || ascii == NULL) {
        return false;
    }
    for (uint64_t i = 0; ; i++) {
        const char16_t c = input[i];
        const uint8_t a = (uint8_t)ascii[i];
        if (a > 127 || c != a) {
            return false;
        }
        if (c == u'\0') {
            return true;
        }
    }
}


static bool string_is_separator(char c, const char *separators);

const char* string_next_word(const char **input, const char *separators, uint64_t *word_size) {
    if (input == NULL || *input == NULL || separators == NULL) {
        return NULL;
    }

    const char *current = *input;
    while (*current != '\0' && string_is_separator(*current, separators)) {
        current++;
    }
    if (*current == '\0') {
        *input = current;
        return NULL;
    }

    const char *word = current;
    while (*current != '\0' && !string_is_separator(*current, separators)) {
        current++;
    }
    if (word_size != NULL) {
        *word_size = (uint64_t)(current - word);
    }
    if (*current != '\0') {
        current++;
    }
    *input = current;
    return word;
}

static bool string_is_separator(const char c, const char *separators) {
    for (uint64_t i = 0; separators[i] != '\0'; i++) {
        if (c == separators[i]) {
            return true;
        }
    }
    return false;
}
