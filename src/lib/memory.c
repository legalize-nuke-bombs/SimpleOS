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
