//
// Created by nikita on 10.12.2026.
//

#include "memory.h"


static void *memset8_raw(void *output, uint8_t u8, uint64_t len);
static void *memset16_raw(void *output, uint16_t u16, uint64_t len);
static void *memset32_raw(void *output, uint32_t u32, uint64_t len);
static void *memcpy64(void *dst, const void *src, uint64_t len);
static void *memcpy8(void *dst, const void *src, uint64_t len);


void *memset64(void *output, const uint64_t u64, uint64_t len) {
    void *const ret = output;
    __asm__ volatile(
        "rep stosq"
        : "+D"(output), "+c"(len)
        : "a"(u64)
        : "memory"
    );
    return ret;
}
void *memset32(void *output, const uint32_t u32, const uint64_t len) {
    const uint64_t qwords = len / 2;
    const uint64_t tail = len % 2;

    if (qwords > 0) {
        const uint64_t pattern = ((uint64_t)u32 << 32) | u32;
        memset64(output, pattern, qwords);
    }
    if (tail > 0) {
        uint8_t *const d = (uint8_t*)output + qwords * 8;
        memset32_raw(d, u32, tail);
    }
    return output;
}
void *memset16(void *output, const uint16_t u16, const uint64_t len) {
    const uint64_t qwords = len / 4;
    const uint64_t tail = len % 4;

    if (qwords > 0) {
        const uint64_t pattern = (uint64_t)u16 * 0x0001000100010001ULL;
        memset64(output, pattern, qwords);
    }
    if (tail > 0) {
        uint8_t *const d = (uint8_t*)output + qwords * 8;
        memset16_raw(d, u16, tail);
    }
    return output;
}
void *memset(void *output, const uint8_t u8, const uint64_t len) {
    const uint64_t qwords = len / 8;
    const uint64_t tail = len % 8;

    if (qwords > 0) {
        const uint64_t pattern = (uint64_t)u8 * 0x0101010101010101ULL;
        memset64(output, pattern, qwords);
    }
    if (tail > 0) {
        uint8_t *const d = (uint8_t*)output + qwords * 8;
        memset8_raw(d, u8, tail);
    }
    return output;
}


void *memcpy(void *dst, const void *src, const uint64_t len) {
    const uint64_t qwords = len / 8;
    const uint64_t tail = len % 8;

    if (qwords > 0) {
        memcpy64(dst, src, qwords);
    }
    if (tail > 0) {
        uint8_t *const d = (uint8_t*)dst + qwords * 8;
        const uint8_t *const s = (const uint8_t*)src + qwords * 8;
        memcpy8(d, s, tail);
    }
    return dst;
}
void *memmove(void *dst, const void *src, const uint64_t len) {
    if (len == 0 || dst == src) {
        return dst;
    }

    const uint64_t dst_address = (uint64_t)dst;
    const uint64_t src_address = (uint64_t)src;
    if (dst_address < src_address || dst_address - src_address >= len) {
        return memcpy(dst, src, len);
    }

    uint64_t tail = len % 8;
    uint64_t qwords = len / 8;

    if (tail > 0) {
        uint8_t *d8 = (uint8_t*)dst + len - 1;
        const uint8_t *s8 = (const uint8_t*)src + len - 1;
        __asm__ volatile(
            "std; rep movsb; cld"
            : "+D"(d8), "+S"(s8), "+c"(tail)
            :
            : "memory"
        );
    }

    if (qwords > 0) {
        uint8_t *d64 = (uint8_t*)dst + (qwords - 1) * 8;
        const uint8_t *s64 = (const uint8_t*)src + (qwords - 1) * 8;
        __asm__ volatile(
            "std; rep movsq; cld"
            : "+D"(d64), "+S"(s64), "+c"(qwords)
            :
            : "memory"
        );
    }

    return dst;
}
int memcmp(const void *s1, const void *s2, uint64_t len) {
    const uint8_t *p1 = s1;
    const uint8_t *p2 = s2;
    if (len == 0 || p1 == p2) {
        return 0;
    }
    while (len >= 8) {
        uint64_t v1;
        uint64_t v2;
        __builtin_memcpy(&v1, p1, 8);
        __builtin_memcpy(&v2, p2, 8);
        if (v1 != v2) {
            break;
        }
        p1 += 8;
        p2 += 8;
        len -= 8;
    }
    while (len > 0) {
        if (*p1 != *p2) {
            return (int)*p1 - (int)*p2;
        }
        p1++;
        p2++;
        len--;
    }
    return 0;
}


static void *memset8_raw(void *output, const uint8_t u8, uint64_t len) {
    void *const ret = output;
    __asm__ volatile(
        "rep stosb"
        : "+D"(output), "+c"(len)
        : "a"(u8)
        : "memory"
    );
    return ret;
}
static void *memset16_raw(void *output, const uint16_t u16, uint64_t len) {
    void *const ret = output;
    __asm__ volatile(
        "rep stosw"
        : "+D"(output), "+c"(len)
        : "a"(u16)
        : "memory"
    );
    return ret;
}
static void *memset32_raw(void *output, const uint32_t u32, uint64_t len) {
    void *const ret = output;
    __asm__ volatile(
        "rep stosl"
        : "+D"(output), "+c"(len)
        : "a"(u32)
        : "memory"
    );
    return ret;
}
static void *memcpy64(void *dst, const void *src, uint64_t len) {
    void *const ret = dst;
    __asm__ volatile(
        "rep movsq"
        : "+D"(dst), "+S"(src), "+c"(len)
        :
        : "memory"
    );
    return ret;
}
static void *memcpy8(void *dst, const void *src, uint64_t len) {
    void *const ret = dst;
    __asm__ volatile(
        "rep movsb"
        : "+D"(dst), "+S"(src), "+c"(len)
        :
        : "memory"
    );
    return ret;
}
