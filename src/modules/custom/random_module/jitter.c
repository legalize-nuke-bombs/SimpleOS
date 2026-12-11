//
// Created by nikita on 11.12.2026.
//

#include "jitter.h"
#include "../../../lib/memory.h"
#include "../../../lib/cpu.h"
#include "../../../lib/math.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../logger_module/logger_module.h"


static uint64_t sm64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}


void jitter_create(struct jitter *this) {
    for (uint32_t i = 0; i < JITTER_MEMORY_LEN; i++) {
        this->memory[i] = sm64(i);
    }
}
void jitter_destroy(struct jitter *this) {
    memset(this, 0, sizeof(struct jitter));
}

void jitter_prepare(struct jitter *this, const uint64_t samples) {
    const uint64_t end = minu64(this->current_sample + samples, JITTER_SAMPLES_NUM);
    for (uint64_t i = this->current_sample; i < end; i++) {
        uint64_t l1;
        cpu_rdtscp(&l1, NULL);

        uint64_t idx = sm64(l1) % JITTER_MEMORY_LEN;
        for (uint64_t j = 0; j < JITTER_SAMPLE_WORK_ITERATIONS; j++) {
            const JITTER_MEMORY_WORD val1 = this->memory[idx];
            idx = val1 % JITTER_MEMORY_LEN;
            const JITTER_MEMORY_WORD val2 = this->memory[idx];
            idx = val2 % JITTER_MEMORY_LEN;

            const JITTER_MEMORY_WORD val3 = sm64(val1 ^ val2);
            this->memory[idx] = val3;
            idx = val3 % JITTER_MEMORY_LEN;
        }

        uint64_t l2;
        cpu_rdtscp(&l2, NULL);

        const JITTER_D1_WORD dl = (JITTER_D1_WORD)(l2 - l1);
        this->d1[i] = dl;
    }
    this->current_sample = end;
}
bool jitter_is_ready(const struct jitter *this) {
    return this->current_sample >= JITTER_SAMPLES_NUM;
}

bool jitter_take(struct jitter *this, uint8_t *output) {
    if (!jitter_is_ready(this)) {
        return false;
    }

    for (uint64_t i = 1; i < JITTER_SAMPLES_NUM; i++) {
        this->d2[i] = (JITTER_D2_WORD)((JITTER_D1_WORD)this->d1[i] - (JITTER_D1_WORD)this->d1[i - 1]);
    }
    for (uint64_t i = 1; i < JITTER_SAMPLES_NUM; i++) {
        this->d3[i] = (JITTER_D3_WORD)((JITTER_D2_WORD)this->d2[i] - (JITTER_D2_WORD)this->d2[i - 1]);
    }

    // TODO REMOVE LOGGING (DEBUG)
    for (uint64_t i = 4; i < JITTER_SAMPLES_NUM; i += 4) {
        LOG(INFO, "%d %d %d %d", this->d3[i - 4], this->d3[i - 3], this->d3[i - 2], this->d3[i - 1]);
    }

    this->current_sample = 0;
    crypto_blake2b(output, sizeof(uint256_t), (const uint8_t *)this->d3, sizeof(this->d3));
    memset(this->d1, 0, sizeof(this->d1));
    memset(this->d2, 0, sizeof(this->d2));
    memset(this->d3, 0, sizeof(this->d3));
    return true;
}