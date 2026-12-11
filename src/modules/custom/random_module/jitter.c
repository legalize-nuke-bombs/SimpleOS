//
// Created by nikita on 11.12.2026.
//

#include "jitter.h"
#include "../../../lib/memory.h"
#include "../../../lib/cpu.h"
#include "../../../lib/monocypher/monocypher.h"


void jitter_create(struct jitter *this) {
    this->memory[0] = 0;
    this->memory[1] = 1;
    for (uint32_t i = 2; i < JITTER_MEMORY_LEN; i++) {
        this->memory[i] = this->memory[i - 1] + this->memory[i - 2];
    }
}
void jitter_destroy(struct jitter *this) {
    memset(this, 0, sizeof(struct jitter));
}

void jitter_next256(struct jitter *this, uint8_t *output) {
    for (uint64_t i = 0; i < JITTER_SAMPLES_NUM; i++) {
        uint64_t l1;
        cpu_rdtscp(&l1, NULL);

        uint64_t idx = l1 % JITTER_MEMORY_LEN;
        for (uint64_t j = 0; j < JITTER_SAMPLE_WORK_ITERATIONS; j++) {
            const JITTER_MEMORY_WORD val1 = this->memory[idx];
            idx = val1 % JITTER_MEMORY_LEN;
            const JITTER_MEMORY_WORD val2 = this->memory[idx];
            idx = val2 % JITTER_MEMORY_LEN;

            const JITTER_MEMORY_WORD val3 = (val1 ^ val2) + 1;
            this->memory[idx] = val3;
            idx = val3 % JITTER_MEMORY_LEN;
        }

        uint64_t l2;
        cpu_rdtscp(&l2, NULL);

        const JITTER_SAMPLE_WORD dl = (JITTER_SAMPLE_WORD)(l2 - l1);
        this->samples[i] = dl;
    }

    if (output) {
        crypto_blake2b(output, sizeof(uint256_t), (const uint8_t*)this->samples, sizeof(this->samples));
    }
}