//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"

#include "../../../lib/cpu.h"
#include "../../../lib/memory.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../interruption_handler_module/interruption_handler_module.h"




static void random_module_on_create();
static void random_module_on_destroy();
const struct module_vtable random_module_vtable = {
    .name = "random",
    .on_create = random_module_on_create,
    .on_destroy = random_module_on_destroy,
};
struct random_module {
    struct module base;
    uint8_t key256[256 / 8];
    uint64_t nonce;
    uint64_t counter;
} random_module;




static void random_module_seed(uint8_t *output, uint64_t len);


static void random_module_on_create() {
    random_module_seed(random_module.key256, sizeof(random_module.key256));
    random_module_seed((uint8_t*)&random_module.nonce, sizeof(random_module.nonce));
    random_module_seed((uint8_t*)&random_module.counter, sizeof(random_module.counter)); random_module.counter /= 2; // No counter overflow
}
static void random_module_on_destroy() {
    memset(random_module.key256, 0, sizeof(random_module.key256));
    memset(&random_module.nonce, 0, sizeof(random_module.nonce));
    memset(&random_module.counter, 0, sizeof(random_module.counter));
}



void random_module_next(uint8_t *output, const uint64_t len) {
    random_module.counter = crypto_chacha20_djb(
        output,
        NULL,
        len,
        random_module.key256,
        (uint8_t*)&random_module.nonce,
        random_module.counter
    );
}
uint8_t random_module_next8() {
    uint8_t output;
    random_module_next((uint8_t*)&output, sizeof(output));
    return output;
}
uint16_t random_module_next16() {
    uint16_t output;
    random_module_next((uint8_t*)&output, sizeof(output));
    return output;
}
uint32_t random_module_next32() {
    uint32_t output;
    random_module_next((uint8_t*)&output, sizeof(output));
    return output;
}
uint64_t random_module_next64() {
    uint64_t output;
    random_module_next((uint8_t*)&output, sizeof(output));
    return output;
}





static bool random_module_rdseed(uint64_t *output);
static bool random_module_rdrand(uint64_t *output);
static bool random_module_jitter(uint64_t *output);

static void random_module_seed(uint8_t *output, const uint64_t len) {
    uint64_t data[12];
    for (uint32_t i = 0; i < 4; i++) random_module_rdseed(&data[i]);
    for (uint32_t i = 4; i < 8; i++) random_module_rdrand(&data[i]);
    for (uint32_t i = 8; i < 12; i++) random_module_jitter(&data[i]);
    crypto_blake2b(output, len, (const uint8_t*)&data, sizeof(data));
}

#define MAX_CPU_RD_ITERATIONS 10
#define JITTER_MEM_LEN 256

static bool random_module_rdseed(uint64_t *output) {
    for (uint8_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdseed(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static bool random_module_rdrand(uint64_t *output) {
    for (uint8_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdrand(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static bool random_module_jitter(uint64_t *output) {
    volatile uint64_t jitter_mem[JITTER_MEM_LEN];
    jitter_mem[0] = 0;
    jitter_mem[1] = 1;
    for (uint32_t i = 2; i < JITTER_MEM_LEN; i++) {
        jitter_mem[i] = jitter_mem[i - 1] + jitter_mem[i - 2];
    }

    volatile uint64_t buffer = 0;
    for (volatile uint32_t i = 0; i < 64; i++) {
        volatile uint64_t l1;
        cpu_rdtscp(&l1, NULL);

        volatile uint32_t idx = l1 % JITTER_MEM_LEN;
        for (volatile uint32_t j = 0; j < 256; j++) {
            const volatile uint64_t val1 = jitter_mem[idx];
            idx = val1 % JITTER_MEM_LEN;
            const volatile uint64_t val2 = jitter_mem[idx];
            idx = val2 % JITTER_MEM_LEN;

            jitter_mem[idx] = val1 + val2;
            if (jitter_mem[idx] % 2 == 0) jitter_mem[idx]++; // No zeroes after overflow
            jitter_mem[idx] *= jitter_mem[idx];

            const volatile uint64_t val3 = jitter_mem[idx];
            idx = val3 % JITTER_MEM_LEN;
        }

        volatile uint64_t l2;
        cpu_rdtscp(&l2, NULL);

        const volatile uint64_t dl = l2 - l1;
        buffer = ((buffer << 3) | (buffer >> 61)) ^ dl;
    }

    *output = buffer;
    return true;
}