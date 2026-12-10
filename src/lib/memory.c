//
// Created by nikita on 10.12.2026.
//

#include "memory.h"


// Vector instructions should not be used in kernel functions


#include <stdint.h>

void *memset(void *output, const uint8_t u8, uint64_t len) {
    void *ret = output;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep stosb"
        : "+D"(output), "+c"(len)
        : "a"(u8)
        : "memory"
    );
    return ret;
}
void *memset16(void *output, const uint16_t u16, uint64_t len) {
    void *ret = output;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep stosw"
        : "+D"(output), "+c"(len)
        : "a"(u16)
        : "memory"
    );
    return ret;
}
void *memset32(void *output, const uint32_t u32, uint64_t len) {
    void *ret = output;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep stosl"
        : "+D"(output), "+c"(len)
        : "a"(u32)
        : "memory"
    );
    return ret;
}
void *memset64(void *output, const uint64_t u64, uint64_t len) {
    void *ret = output;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep stosq"
        : "+D"(output), "+c"(len)
        : "a"(u64)
        : "memory"
    );
    return ret;
}


static void *memcpy64(void *dst, const void *src, uint64_t len) {
    void *ret = dst;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep movsq"
        : "+D"(dst), "+S"(src), "+c"(len)
        :
        : "memory"
    );
    return ret;
}
static void *memcpy8(void *dst, const void *src, uint64_t len) {
    void *ret = dst;
    __asm__ __volatile__ (
        "cld\n\t"
        "rep movsb"
        : "+D"(dst), "+S"(src), "+c"(len)
        :
        : "memory"
    );
    return ret;
}
void *memcpy(void *dst, const void *src, const uint64_t len) {
    const uint64_t qwords = len / 8;
    const uint64_t tail = len % 8;

    if (qwords > 0) {
        memcpy64(dst, src, qwords);
    }
    if (tail > 0) {
        uint8_t *d = (uint8_t *)dst + qwords * 8;
        const uint8_t *s = (const uint8_t *)src + qwords * 8;
        memcpy8(d, s, tail);
    }
    return dst;
}
