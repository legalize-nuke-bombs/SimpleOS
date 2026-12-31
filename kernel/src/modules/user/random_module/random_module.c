//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"
#include <shared/cpu.h>
#include <shared/memory.h>
#include <shared/monocypher/monocypher.h>
#include "jitter.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/user/clock_smart_module/clock_smart_module.h"


#define MAX_CPU_RD_ITERATIONS 8
#define MEMORY_NOISE_SIZE (64 * 1024)

#define RESEED_INTERVAL_DEFAULT_SECONDS ((uint64_t)60)
#define RESEED_INTERVAL_MIN_SECONDS ((uint64_t)1)
#define RESEED_INTERVAL_MAX_SECONDS ((uint64_t)86400)
#define NANOSECONDS_PER_SECOND 1000000000ULL
#define JITTER_MAX_SAMPLES_PER_TICK 8


static void random_module_on_create();
static void random_module_on_destroy();
const struct user_module_vtable random_module_vtable = {
    .base.name = "random",
    .base.on_create = random_module_on_create,
    .base.on_destroy = random_module_on_destroy,
    MODULE_DEPS(&timer_module, &heap_module, &config_module, &clock_smart_module)
};
struct random_module {
    struct user_module base;

    struct jitter jitter;

    uint256_t key;
    uint64_t nonce;
    uint64_t counter;
    bool ready;
    bool rdseed_supported;
    bool rdrand_supported;
    bool memory_noise_warning_emitted;

    uint64_t reseed_started_ns;
    uint64_t reseed_deadline_ns;
    uint64_t reseed_interval_seconds;
} random_module;




static void random_module_reseed();
static void random_module_handle_timer(void *listener, void *context);

static void random_module_on_create() {
    random_module.ready = false;
    random_module.memory_noise_warning_emitted = false;
    random_module.reseed_started_ns = 0;
    random_module.reseed_deadline_ns = 0;
    random_module.rdseed_supported = cpu_supports_rdseed();
    random_module.rdrand_supported = cpu_supports_rdrand();
    if (!random_module.rdseed_supported) {
        LOG(WARN, "Random module RDSEED is unsupported, using other entropy sources");
    }
    if (!random_module.rdrand_supported) {
        LOG(WARN, "Random module RDRAND is unsupported, using other entropy sources");
    }

    const setting_status status = config_module_get_u64(
        "random_reseed_interval",
        RESEED_INTERVAL_DEFAULT_SECONDS,
        &random_module.reseed_interval_seconds
    );
    if (status == setting_status_not_found) {
        random_module.reseed_interval_seconds = RESEED_INTERVAL_DEFAULT_SECONDS;
    }
    else if (status != setting_status_ok ||
             random_module.reseed_interval_seconds < RESEED_INTERVAL_MIN_SECONDS ||
             random_module.reseed_interval_seconds > RESEED_INTERVAL_MAX_SECONDS) {
        random_module.reseed_interval_seconds = RESEED_INTERVAL_DEFAULT_SECONDS;
        LOG(WARN, "Random module invalid random_reseed_interval, fallback to %llu", (unsigned long long)random_module.reseed_interval_seconds);
    }

    jitter_create(&random_module.jitter);
    random_module_reseed();
    if (!timer_module_subscribe(&random_module, random_module_handle_timer)) {
        PANIC(random_module_vtable.base.name, "Failed to subscribe to timer");
    }
}
static void random_module_on_destroy() {
    random_module.ready = false;
    random_module.memory_noise_warning_emitted = false;
    random_module.reseed_started_ns = 0;
    random_module.reseed_deadline_ns = 0;
    timer_module_unsubscribe(&random_module);
    memset(&random_module.key, 0, sizeof(random_module.key));
    memset(&random_module.counter, 0, sizeof(random_module.counter));
    memset(&random_module.nonce, 0, sizeof(random_module.nonce));
    jitter_destroy(&random_module.jitter);
}



static void random_module_handle_timer(void *listener, void *context) {
    uint64_t now;
    if (!clock_dumb_get_ns(&now)) {
        return;
    }

    uint64_t target_samples = JITTER_SAMPLES_NUM;
    if (now < random_module.reseed_deadline_ns && now >= random_module.reseed_started_ns) {
        const uint64_t interval_ns = random_module.reseed_deadline_ns - random_module.reseed_started_ns;
        if (interval_ns) {
            target_samples = (uint64_t)JITTER_SAMPLES_NUM * (now - random_module.reseed_started_ns) / interval_ns;
        }
    }
    if (target_samples > random_module.jitter.current_sample) {
        const uint64_t remaining = target_samples - random_module.jitter.current_sample;
        jitter_prepare(&random_module.jitter, remaining < JITTER_MAX_SAMPLES_PER_TICK ? remaining : JITTER_MAX_SAMPLES_PER_TICK);
    }
    if (now >= random_module.reseed_deadline_ns && jitter_is_ready(&random_module.jitter)) {
        random_module_reseed();
    }
}





bool random_module_next(uint8_t *output, const uint64_t len) {
    if (len == 0) {
        return true;
    }
    if (output == nullptr) {
        return false;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (!random_module.ready) {
        PANIC(random_module_vtable.base.name, "Random is not ready");
    }

    random_module.counter = crypto_chacha20_djb(
        output,
        nullptr,
        len,
        (uint8_t*)&random_module.key,
        (uint8_t*)&random_module.nonce,
        random_module.counter
    );

    uint256_t next_key;
    random_module.counter = crypto_chacha20_djb(
        (uint8_t*)&next_key,
        nullptr,
        sizeof(next_key),
        (uint8_t*)&random_module.key,
        (uint8_t*)&random_module.nonce,
        random_module.counter
    );

    memcpy(&random_module.key, &next_key, sizeof(next_key));
    memset(&next_key, 0, sizeof(next_key));
    cpu_interrupts_restore(interrupt_flags);
    return true;
}










static bool random_module_rdseed64(uint64_t *output) {
    if (!random_module.rdseed_supported) {
        *output = 0;
        return false;
    }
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
    if (!random_module.rdrand_supported) {
        *output = 0;
        return false;
    }
    for (uint32_t i = 0; i < MAX_CPU_RD_ITERATIONS; i++) {
        if (cpu_rdrand(output)) {
            return true;
        }
        cpu_pause();
    }
    *output = 0;
    return false;
}

static bool random_module_memory_noise256(uint8_t *output) {
    void *ptr = heap_module_allocate(MEMORY_NOISE_SIZE);
    if (ptr == nullptr) {
        if (!random_module.memory_noise_warning_emitted) {
            LOG(WARN, "Random module failed to allocate memory for evaluating memory noise");
            random_module.memory_noise_warning_emitted = true;
        }
        memset(output, 0, sizeof(uint256_t));
        return false;
    }
    crypto_blake2b(output, sizeof(uint256_t), ptr, MEMORY_NOISE_SIZE);
    heap_module_free(ptr);
    return true;
}


static void random_module_seed(uint8_t *output, const uint64_t len) {
    uint64_t data[16];
    if (random_module.ready) {
        memcpy(&data[0], &random_module.key, sizeof(random_module.key));
    }
    else {
        random_module_memory_noise256((uint8_t*)&data[0]);
    }
    for (uint32_t i = 4; i < 8; i++) random_module_rdseed64(&data[i]);
    for (uint32_t i = 8; i < 12; i++) random_module_rdrand64(&data[i]);
    while (!jitter_take256(&random_module.jitter, (uint8_t*)&data[12])) {
        jitter_prepare(&random_module.jitter, JITTER_SAMPLES_NUM);
    }
    crypto_blake2b(output, len, (const uint8_t*)&data, sizeof(data));
    memset(data, 0, sizeof(data));
}

static void random_module_reseed() {
    random_module_seed((uint8_t*)&random_module.key, sizeof(random_module.key));
    random_module.ready = true;

    uint64_t now;
    if (!clock_dumb_get_ns(&now)) {
        random_module.reseed_started_ns = 0;
        random_module.reseed_deadline_ns = 0;
        return;
    }
    random_module.reseed_started_ns = now;
    const uint64_t interval_ns = random_module.reseed_interval_seconds * NANOSECONDS_PER_SECOND;
    random_module.reseed_deadline_ns = now > UINT64_MAX - interval_ns ? UINT64_MAX : now + interval_ns;
}