//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"
#include "../../../lib/cpu.h"
#include "../../../lib/memory.h"
#include "../../../lib/monocypher/monocypher.h"
#include "jitter.h"


#define MAX_CPU_RD_ITERATIONS 1024


static void random_module_on_create();
static void random_module_on_destroy();
const struct module_vtable random_module_vtable = {
    .name = "random",
    .on_create = random_module_on_create,
    .on_destroy = random_module_on_destroy
};
struct random_module {
    struct module base;

    struct jitter jitter;

    uint8_t key256[256 / 8];
    uint64_t nonce;
    uint64_t counter;
} random_module;




static void random_module_seed(uint8_t *output, uint64_t len);
static void random_module_on_create() {
    jitter_create(&random_module.jitter);
    random_module_seed(random_module.key256, sizeof(random_module.key256));
}
static void random_module_on_destroy() {
    memset(random_module.key256, 0, sizeof(random_module.key256));
    memset(&random_module.counter, 0, sizeof(random_module.counter));
    memset(&random_module.nonce, 0, sizeof(random_module.nonce));
    jitter_destroy(&random_module.jitter);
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










static bool random_module_rdseed64(uint64_t *output) {
    for (uint32_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdseed(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static bool random_module_rdrand64(uint64_t *output) {
    for (uint32_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdrand(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}


static void random_module_seed(uint8_t *output, const uint64_t len) {
    uint64_t data[12];
    for (uint32_t i = 0; i < 4; i++) random_module_rdseed64(&data[i]);
    for (uint32_t i = 4; i < 8; i++) random_module_rdrand64(&data[i]);
    jitter_next256(&random_module.jitter, (uint8_t*)&data[8]);
    crypto_blake2b(output, len, (const uint8_t*)&data, sizeof(data));
}