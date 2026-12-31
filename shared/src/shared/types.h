//
// Created by nikita on 06.12.2026.
//

#pragma once

#include <stddef.h>
#include <stdint.h>

typedef __CHAR16_TYPE__ char16_t;
typedef __CHAR32_TYPE__ char32_t;

typedef struct {
    uint64_t data[2];
} uint128_t;

typedef struct {
    uint64_t data[4];
} uint256_t;

typedef struct {
    uint64_t data[8];
} uint512_t;

typedef float float32 __attribute__((mode(SF)));
typedef float float64 __attribute__((mode(DF)));
