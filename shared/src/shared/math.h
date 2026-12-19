//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_SHARED_MATH_H
#define SIMPLEOS_SHARED_MATH_H

#include "types.h"

#define MATH_1K 1000
#define MATH_1B (MATH_1K * MATH_1K * MATH_1K)

uint64_t minu64(uint64_t a, uint64_t b);
uint64_t maxu64(uint64_t a, uint64_t b);

uint32_t maxu32(uint32_t a, uint32_t b);
uint32_t minu32(uint32_t a, uint32_t b);

uint32_t isqrt32(uint32_t n);

#endif //SIMPLEOS_SHARED_MATH_H
