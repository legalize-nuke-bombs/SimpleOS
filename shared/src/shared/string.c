//
// Created by nikita on 06.12.2026.
//

#include "string.h"
#include "memory.h"


static uint32_t string_parse_digit(char c);
static bool string_is_separator(char c, const char *separators);


uint64_t strlen(const char *input) {
    if (input == nullptr) {
        return 0;
    }
    const char *cursor = input;
    while (*cursor) {
        cursor++;
    }
    return (uint64_t)(cursor - input);
}
char *strchr(const char *input, const int ch) {
    while (*input != '\0') {
        if (*input == (char)ch) {
            return (char*)input;
        }
        input++;
    }
    return ch == '\0' ? (char*)input : nullptr;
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
        const uint8_t c1 = (uint8_t)to_lower(*first);
        const uint8_t c2 = (uint8_t)to_lower(*second);
        if (c1 != c2) {
            return (int)c1 - (int)c2;
        }
        first++;
        second++;
    }
    return (int)(uint8_t)to_lower(*first) - (int)(uint8_t)to_lower(*second);
}


char *stpcpy(char *output, const char *input) {
    while ((*output = *input) != '\0') {
        output++;
        input++;
    }
    return output;
}
char *strdup(const char *string, void *(*alloc)(uint64_t)) {
    if (string == nullptr || alloc == nullptr) {
        return nullptr;
    }
    const uint64_t total_size = strlen(string) + 1;
    char *const copy = alloc(total_size);
    if (copy == nullptr) {
        return nullptr;
    }
    memcpy(copy, string, total_size);
    return copy;
}


bool is_space(const char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
char to_lower(const char c) {
    return c >= 'A' && c <= 'Z' ? (char)(c + ('a' - 'A')) : c;
}


bool string_parse_u64(const char *begin, const char *end, const int32_t base, uint64_t *output) {
    if (begin == nullptr || end == nullptr || output == nullptr || begin > end ||
        (base != 0 && (base < 2 || base > 36))) {
        return false;
    }

    const char *current = begin;
    while (current < end && is_space(*current)) {
        current++;
    }

    bool negative = false;
    if (current < end && (*current == '+' || *current == '-')) {
        negative = *current == '-';
        current++;
    }

    int32_t actual_base = base;
    if ((actual_base == 0 || actual_base == 16) && end - current >= 3 &&
        current[0] == '0' && to_lower(current[1]) == 'x' && string_parse_digit(current[2]) < 16) {
        actual_base = 16;
        current += 2;
    }
    else if (actual_base == 0) {
        actual_base = current < end && current[0] == '0' ? 8 : 10;
    }

    const char *const digits = current;
    uint64_t value = 0;
    bool overflow = false;
    while (current < end) {
        const uint32_t digit = string_parse_digit(*current);
        if (digit >= (uint32_t)actual_base) {
            break;
        }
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
        return false;
    }
    while (current < end && is_space(*current)) {
        current++;
    }
    if (current != end || overflow) {
        return false;
    }

    *output = negative ? 0 - value : value;
    return true;
}


bool string16_from_ascii(const char *input, char16_t *output, const uint64_t capacity) {
    if (input == nullptr || output == nullptr || capacity == 0) {
        return false;
    }

    uint64_t len = 0;
    while (len < capacity) {
        const uint8_t c = (uint8_t)input[len];
        if (c > 127) {
            return false;
        }
        if (c == '\0') {
            break;
        }
        len++;
    }
    if (len == capacity) {
        return false;
    }

    for (uint64_t i = 0; i <= len; i++) {
        output[i] = (char16_t)(uint8_t)input[i];
    }
    return true;
}
bool string16_to_ascii(const char16_t *input, char *output, const uint64_t capacity) {
    if (input == nullptr || output == nullptr || capacity == 0) {
        return false;
    }

    uint64_t len = 0;
    while (len < capacity) {
        const char16_t c = input[len];
        if (c > 127) {
            return false;
        }
        if (c == u'\0') {
            break;
        }
        len++;
    }
    if (len == capacity) {
        return false;
    }

    for (uint64_t i = 0; i <= len; i++) {
        output[i] = (char)input[i];
    }
    return true;
}
bool string16_equals_ascii(const char16_t *input, const char *ascii) {
    if (input == nullptr || ascii == nullptr) {
        return false;
    }

    uint64_t i = 0;
    while (true) {
        const char16_t c = input[i];
        const uint8_t a = (uint8_t)ascii[i];
        if (a > 127 || c != a) {
            return false;
        }
        if (c == u'\0') {
            return true;
        }
        i++;
    }
}


const char *string_next_word(const char **input, const char *separators, uint64_t *word_size) {
    if (input == nullptr || *input == nullptr || separators == nullptr) {
        return nullptr;
    }

    const char *current = *input;
    while (*current != '\0' && string_is_separator(*current, separators)) {
        current++;
    }
    if (*current == '\0') {
        *input = current;
        return nullptr;
    }

    const char *const word = current;
    while (*current != '\0' && !string_is_separator(*current, separators)) {
        current++;
    }
    if (word_size != nullptr) {
        *word_size = (uint64_t)(current - word);
    }
    if (*current != '\0') {
        current++;
    }
    *input = current;
    return word;
}


static uint32_t string_parse_digit(const char c) {
    const char lowered = to_lower(c);
    if (lowered >= '0' && lowered <= '9') {
        return (uint32_t)(lowered - '0');
    }
    if (lowered >= 'a' && lowered <= 'z') {
        return (uint32_t)(lowered - 'a') + 10;
    }
    return UINT32_MAX;
}
static bool string_is_separator(const char c, const char *separators) {
    for (uint64_t i = 0; separators[i] != '\0'; i++) {
        if (c == separators[i]) {
            return true;
        }
    }
    return false;
}
