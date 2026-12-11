//
// Created by nikita on 11.12.2026.
//

#ifndef SIMPLEOS_JITTER_H
#define SIMPLEOS_JITTER_H

#include "../../../lib/types.h"

#define JITTER_MEMORY_SIZE (128 * 1024)
#define JITTER_MEMORY_WORD uint64_t
#define JITTER_MEMORY_LEN (JITTER_MEMORY_SIZE / sizeof(JITTER_MEMORY_WORD))

#define JITTER_SAMPLE_WORD uint32_t
#define JITTER_SAMPLES_NUM (1024)
#define JITTER_SAMPLE_WORK_ITERATIONS 16

struct jitter {
    volatile JITTER_MEMORY_WORD memory[JITTER_MEMORY_LEN];
    volatile JITTER_SAMPLE_WORD samples[JITTER_SAMPLES_NUM];
};

void jitter_create(struct jitter *this);
void jitter_destroy(struct jitter *this);

void jitter_next256(struct jitter *this, uint8_t *output);

#endif //SIMPLEOS_JITTER_H
