//
// Created by nikita on 06.12.2026.
//

#include "string.h"
#include "memory.h"
#include "limits.h"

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



void string_from_uint64_t(uint64_t input, char* output) {
    if (input == 0) {
        output[0] = '0';
        output[1] = '\0';
        return;
    }

    uint64_t i = 0;
    while (input > 0) {
        output[i++] = '0' + (input % 10);
        input /= 10;
    }
    output[i] = '\0';

    for (uint64_t l = 0, r = i - 1; l < r; l++, r--) {
        const char tmp = output[l];
        output[l] = output[r];
        output[r] = tmp;
    }
}



bool parse_str_eq(const char *slice, const uint64_t len, const char *cstr) {
    for (uint64_t i = 0; i < len; i++) {
        if (cstr[i] == '\0' || slice[i] != cstr[i]) {
            return false;
        }
    }
    return cstr[len] == '\0';
}

bool parse_u64(const char *s, const uint64_t len, uint64_t *out) {
    if (len == 0) return false;
    uint64_t val = 0;

    for (uint64_t i = 0; i < len; i++) {
        const char c = s[i];
        if (c < '0' || c > '9') return false;
        const uint64_t digit = (uint64_t)(c - '0');
        if (val > (UINT64_MAX - digit) / 10) return false;
        val = val * 10 + digit;
    }

    *out = val;
    return true;
}

bool parse_i64(const char *s, const uint64_t len, int64_t *out) {
    if (len == 0) return false;
    bool neg = false;
    uint64_t i = 0;

    if (s[0] == '-') { neg = true; i = 1; }
    else if (s[0] == '+') { i = 1; }

    uint64_t uval = 0;
    if (!parse_u64(s + i, len - i, &uval)) return false;

    if (neg) {
        if (uval > (uint64_t)INT64_MAX + 1ULL) return false;
        *out = (uval == (uint64_t)INT64_MAX + 1ULL) ? INT64_MIN : -(int64_t)uval;
    } else {
        if (uval > (uint64_t)INT64_MAX) return false;
        *out = (int64_t)uval;
    }
    return true;
}

bool parse_f64(const char *s, const uint64_t len, float64 *out) {
    if (len == 0) return false;
    uint64_t i = 0;
    bool neg = false;

    if (s[0] == '-') { neg = true; i++; }
    else if (s[0] == '+') { i++; }

    float64 res = 0.0;
    bool has_digits = false;

    while (i < len && s[i] >= '0' && s[i] <= '9') {
        res = res * 10.0 + (float64)(s[i++] - '0');
        has_digits = true;
    }

    if (i < len && s[i] == '.') {
        i++;
        float64 frac = 0.1;
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            res += (float64)(s[i++] - '0') * frac;
            frac *= 0.1;
            has_digits = true;
        }
    }

    if (!has_digits || i != len) return false;
    *out = neg ? -res : res;
    return true;
}