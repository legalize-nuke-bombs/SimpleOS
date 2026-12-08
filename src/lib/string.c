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



char *stpcpy(char *dest, const char *src) {
    while ((*dest = *src) != '\0') {
        dest++;
        src++;
    }
    return dest;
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

















static void put_char(char** it, char* end, const char c) {
    if (*it < end) {
        **it = c;
    }
    (*it)++;
}

static void put_str(char** it, char* end, const char* s, const int precision) {
    if (!s) s = "(null)";
    int count = 0;
    while (*s && (precision < 0 || count < precision)) {
        put_char(it, end, *s++);
        count++;
    }
}

static void put_uint(char** it, char* end, uint64_t val, const uint64_t base, const int uppercase) {
    const char* digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    char tmp[21];
    uint64_t i = 0;

    do {
        tmp[i++] = digits[val % base];
        val /= base;
    } while (val > 0);

    while (i > 0) {
        put_char(it, end, tmp[--i]);
    }
}

static void put_int(char** it, char* end, const int64_t val) {
    if (val < 0) {
        put_char(it, end, '-');
        put_uint(it, end, (uint64_t)(-(val + 1)) + 1, 10, 0);
    }
    else {
        put_uint(it, end, (uint64_t)val, 10, 0);
    }
}

static uint64_t vsnprintf(char* buf, const uint64_t size, const char* fmt, va_list args) {
    char* it = buf;
    char* end = (size > 0) ? (buf + size - 1) : buf;

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            put_char(&it, end, *fmt);
            continue;
        }

        fmt++;
        if (!*fmt) break;

        int precision = -1;
        if (*fmt == '.') {
            fmt++;
            if (*fmt == '*') {
                precision = va_arg(args, int);
                fmt++;
            } else {
                precision = 0;
                while (*fmt >= '0' && *fmt <= '9') {
                    precision = precision * 10 + (*fmt - '0');
                    fmt++;
                }
            }
            if (!*fmt) break;
        }

        int is_long_long = 0;
        if (fmt[0] == 'l' && fmt[1] == 'l') {
            is_long_long = 1;
            fmt += 2;
        }

        switch (*fmt) {
            case '%': put_char(&it, end, '%'); break;
            case 'c': put_char(&it, end, (char)va_arg(args, int)); break;
            case 's': put_str(&it, end, va_arg(args, const char*), precision); break;
            case 'd':
            case 'i': {
                const int64_t v = is_long_long ? va_arg(args, int64_t) : va_arg(args, int);
                put_int(&it, end, v);
                break;
            }
            case 'u': {
                const uint64_t v = is_long_long ? va_arg(args, uint64_t) : va_arg(args, unsigned int);
                put_uint(&it, end, v, 10, 0);
                break;
            }
            case 'x':
            case 'X': {
                const uint64_t v = is_long_long ? va_arg(args, uint64_t) : va_arg(args, unsigned int);
                put_uint(&it, end, v, 16, *fmt == 'X');
                break;
            }
            case 'p': {
                put_str(&it, end, "0x", -1);
                put_uint(&it, end, (uint64_t)va_arg(args, void*), 16, 0);
                break;
            }
            default:
                put_char(&it, end, '%');
                put_char(&it, end, *fmt);
                break;
        }
    }

    if (size > 0) {
        if (it <= end) *it = '\0';
        else *end = '\0';
    }

    return (uint64_t)(it - buf);
}

uint64_t snprintf(char* buf, const uint64_t size, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    const uint64_t ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    return ret;
}