//
// Created by nikita on 11.12.2026.
//

#ifndef SIMPLEOS_JITTER_H
#define SIMPLEOS_JITTER_H

#include "../../../lib/types.h"

#define JITTER_MEMORY_SIZE (1 * 1024 * 1024) // Bigger table => more cache misses => more entropy
#define JITTER_MEMORY_WORD uint64_t
#define JITTER_MEMORY_LEN (JITTER_MEMORY_SIZE / sizeof(JITTER_MEMORY_WORD))

#define JITTER_D1_WORD int16_t
#define JITTER_D2_WORD int16_t
#define JITTER_D3_WORD int8_t
#define JITTER_SAMPLES_NUM (2048) // More samples => less entropy per sample is required => safer
#define JITTER_SAMPLE_WORK_ITERATIONS 16

struct jitter {
    volatile JITTER_MEMORY_WORD memory[JITTER_MEMORY_LEN];
    volatile JITTER_D1_WORD d1[JITTER_SAMPLES_NUM];
    volatile JITTER_D2_WORD d2[JITTER_SAMPLES_NUM];
    volatile JITTER_D3_WORD d3[JITTER_SAMPLES_NUM];
};

void jitter_create(struct jitter *this);
void jitter_destroy(struct jitter *this);

void jitter_next256(struct jitter *this, uint8_t *output);

#endif //SIMPLEOS_JITTER_H
