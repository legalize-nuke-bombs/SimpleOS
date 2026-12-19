//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_SHARED_TYPES_H
#define SIMPLEOS_SHARED_TYPES_H

typedef __INT8_TYPE__   int8_t;
typedef __UINT8_TYPE__  uint8_t;
typedef __INT16_TYPE__  int16_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __INT32_TYPE__  int32_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __INT64_TYPE__  int64_t;
typedef __UINT64_TYPE__ uint64_t;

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

#define bool  _Bool
#define true  1
#define false 0

#ifndef NULL
#define NULL (void*)0
#endif


#endif //SIMPLEOS_SHARED_TYPES_H
