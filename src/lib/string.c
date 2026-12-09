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














static void put_char(char** it, const char* end, const char c) {
    if (*it < end) {
        **it = c;
    }
    (*it)++;
}
static void put_str(char** it, const char* end, const char* s, const int precision) {
    if (!s) s = "(null)";
    int count = 0;
    while (*s && (precision < 0 || count < precision)) {
        put_char(it, end, *s++);
        count++;
    }
}
static void put_uint(char** it, const char* end, uint64_t val, const uint64_t base, const int uppercase) {
    const char* digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    char tmp[21];
    uint64_t i = 0;
    do {
        tmp[i++] = digits[val % base];
        val /= base;
    }
    while (val > 0);
    while (i > 0) {
        put_char(it, end, tmp[--i]);
    }
}
static void put_int(char** it, const char* end, const int64_t val) {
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
            }
            else {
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