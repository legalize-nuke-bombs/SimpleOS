//
// Created by nikita on 10.12.2026.
//

#include "memory.h"


#include "memory.h"


static void *memset8_raw(void *output, const uint8_t u8, uint64_t len) {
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
static void *memset16_raw(void *output, const uint16_t u16, uint64_t len) {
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
static void *memset32_raw(void *output, const uint32_t u32, uint64_t len) {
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
void *memset32(void *output, const uint32_t u32, const uint64_t len) {
    const uint64_t qwords = len / 2;
    const uint64_t tail = len % 2;

    if (qwords > 0) {
        const uint64_t pattern = ((uint64_t)u32 << 32) | u32;
        memset64(output, pattern, qwords);
    }
    if (tail > 0) {
        uint32_t *d = (uint32_t *)output + qwords * 2;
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
        uint16_t *d = (uint16_t *)output + qwords * 4;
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
        uint8_t *d = (uint8_t *)output + qwords * 8;
        memset8_raw(d, u8, tail);
    }
    return output;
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

void *memmove(void *dst, const void *src, const uint64_t len) {
    if (len == 0 || dst == src) {
        return dst;
    }

    const uint64_t dst_address = (uint64_t)dst;
    const uint64_t src_address = (uint64_t)src;
    if (dst_address < src_address || dst_address - src_address >= len) {
        return memcpy(dst, src, len);
    }

    uint8_t *backward_dst = (uint8_t *)dst + len - 1;
    const uint8_t *backward_src = (const uint8_t *)src + len - 1;
    uint64_t backward_len = len;
    __asm__ __volatile__ (
        "std\n\t"
        "rep movsb\n\t"
        "cld"
        : "+D"(backward_dst), "+S"(backward_src), "+c"(backward_len)
        :
        : "memory"
    );
    return dst;
}








static int memcmp8_raw(const void *s1, const void *s2, uint64_t len) {
    if (len == 0) {
        return 0;
    }
    int diff = 0;
    __asm__ __volatile__ (
        "cld\n\t"
        "repe cmpsb\n\t"
        "je 1f\n\t"
        "movzbl -1(%%rdi), %%eax\n\t"
        "movzbl -1(%%rsi), %%edx\n\t"
        "subl %%edx, %%eax\n\t"
        "movl %%eax, %0\n"
        "1:"
        : "=r"(diff), "+D"(s1), "+S"(s2), "+c"(len)
        :
        : "eax", "edx", "cc", "memory"
    );
    return diff;
}
static uint64_t memcmp64_raw(const void *s1, const void *s2, uint64_t qwords) {
    if (qwords == 0) {
        return 0;
    }
    __asm__ __volatile__ (
        "cld\n\t"
        "repe cmpsq\n\t"
        "je 1f\n\t"
        "incq %%rcx\n"
        "1:"
        : "+D"(s1), "+S"(s2), "+c"(qwords)
        :
        : "cc", "memory"
    );
    return qwords;
}
int memcmp(const void *s1, const void *s2, const uint64_t len) {
    if (len == 0 || s1 == s2) {
        return 0;
    }

    const uint64_t qwords = len / 8;
    const uint64_t tail = len % 8;

    if (qwords > 0) {
        const uint64_t rem = memcmp64_raw(s1, s2, qwords);
        if (rem > 0) {
            const uint64_t matched = qwords - rem;
            return memcmp8_raw((const uint8_t *)s1 + matched * 8, (const uint8_t *)s2 + matched * 8, 8);
        }
    }

    if (tail > 0) {
        return memcmp8_raw((const uint8_t *)s1 + qwords * 8, (const uint8_t *)s2 + qwords * 8, tail);
    }

    return 0;
}
