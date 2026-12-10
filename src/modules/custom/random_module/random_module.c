//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../interruption_handler_module/interruption_handler_module.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/string.h"


// TODO More entropy sources


static void random_module_on_create();
static void random_module_on_destroy();
const struct module_vtable random_module_vtable = {
    .name = "random",
    .on_create = random_module_on_create,
    .on_destroy = random_module_on_destroy,
};
struct random_module {
    struct module base;
} random_module;


static void random_module_on_create() {

}
static void random_module_on_destroy() {

}


static bool random_module_try_cpu_rdrand(uint64_t *output) {
    for (uint8_t i = 0; i < 10; i++) {
        uint8_t ok;
        __asm__ volatile ("rdrand %0; setc %1" : "=r" (*output), "=qm" (ok));
        if (ok) {
            return true;
        }
    }
    *output = 0;
    return false;
}


void random_module_next_secure(uint64_t *output) {
    if (output == NULL) {
        return;
    }

    uint64_t data[2] = {};
    random_module_try_cpu_rdrand(&data[0]);
    data[1] = interruption_handler_module_calls_count(interruption_code_irq_0); // TODO debug experiment, replace

    crypto_blake2b((uint8_t*)output, sizeof(*output), (const uint8_t*)&data, sizeof(data));

    // TODO Debug, remove
    {
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "CPU RDRAND: %llu. IRQ0_COUNT: %llu. OUTPUT: %llu", data[0], data[1], *output);
        logger_module_logln(buffer);
        logger_module_flush();
    }
}