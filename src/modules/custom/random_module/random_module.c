//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"

#include "../../../lib/cpu.h"
#include "../../../lib/memory.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../../../lib/math.h"
#include "../interruption_handler_module/interruption_handler_module.h"
#include "../logger_module/logger_module.h"
#include "../timer_module/timer_module.h"


#define RESEED_INTERVAL ((uint64_t)300 * (uint64_t)MATH_1B)
#define MAX_CPU_RD_ITERATIONS 256

#define JITTER_MEM_SIZE (1024 * 1024) // Jitter mem size should not be in l1 cache for better random
#define JITTER_MEM_LEN (JITTER_MEM_SIZE / sizeof(uint64_t))
#define JITTER_SAMPLES 256
#define JITTER_WORK_ITERATIONS_PER_SAMPLE 64


static void random_module_on_create();
static void random_module_on_destroy();
static void random_module_on_start();
static void random_module_on_stop();
const struct module_vtable random_module_vtable = {
    .name = "random",
    .on_create = random_module_on_create,
    .on_destroy = random_module_on_destroy,
    .on_start = random_module_on_start,
    .on_stop = random_module_on_stop,
};
struct random_module {
    struct module base;

    uint64_t reseed_timer;

    uint8_t key256[256 / 8];
    uint64_t nonce;
    uint64_t counter;

    volatile uint64_t jitter_mem[JITTER_MEM_LEN];
} random_module;





static void random_module_jitter_mem_create();
static void random_module_reseed();
static void random_module_on_create() {
    random_module_jitter_mem_create();
    random_module_reseed();
}
static void random_module_on_destroy() {
    memset(random_module.key256, 0, sizeof(random_module.key256));
    memset(&random_module.nonce, 0, sizeof(random_module.nonce));
    memset(&random_module.counter, 0, sizeof(random_module.counter));
}



static void random_module_handle_timer(void *listener, void *context);
static void random_module_on_start() {
    timer_module_subscribe(&random_module, random_module_handle_timer);
}
static void random_module_on_stop() {
    timer_module_unsubscribe(&random_module);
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










static void random_module_seed(uint8_t *output, uint64_t len);
static void random_module_reseed() {
    LOG(INFO, "Random reseed");
    random_module.reseed_timer = 0;
    random_module_seed(random_module.key256, sizeof(random_module.key256));
    random_module_seed((uint8_t*)&random_module.nonce, sizeof(random_module.nonce));
    random_module_seed((uint8_t*)&random_module.counter, sizeof(random_module.counter)); random_module.counter /= 2; // No counter overflow
}





static void random_module_handle_timer(void *listener, void *context) {
    const struct timer_callback_args *cnt = context;
    random_module.reseed_timer += cnt->nanoseconds;
    if (random_module.reseed_timer >= RESEED_INTERVAL) {
        random_module_reseed();
    }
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








static bool random_module_rdseed(uint64_t *output) {
    for (uint32_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdseed(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static bool random_module_rdrand(uint64_t *output) {
    for (uint32_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdrand(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static void random_module_jitter_mem_create() {
    random_module.jitter_mem[0] = 0;
    random_module.jitter_mem[1] = 1;
    for (uint32_t i = 2; i < JITTER_MEM_LEN; i++) {
        random_module.jitter_mem[i] = random_module.jitter_mem[i - 1] + random_module.jitter_mem[i - 2];
    }
}

static bool random_module_jitter(uint64_t *output) {
    volatile uint64_t buffer = 0;
    for (volatile uint32_t i = 0; i < JITTER_SAMPLES; i++) {
        volatile uint64_t l1;
        cpu_rdtscp(&l1, NULL);

        volatile uint32_t idx = l1 % JITTER_MEM_LEN;
        for (volatile uint32_t j = 0; j < JITTER_WORK_ITERATIONS_PER_SAMPLE; j++) {
            const volatile uint64_t val1 = random_module.jitter_mem[idx];
            idx = val1 % JITTER_MEM_LEN;
            const volatile uint64_t val2 = random_module.jitter_mem[idx];
            idx = val2 % JITTER_MEM_LEN;

            random_module.jitter_mem[idx] = val1 + val2;

            const volatile uint64_t val3 = random_module.jitter_mem[idx];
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