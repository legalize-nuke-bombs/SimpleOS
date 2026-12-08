//
// Created by nikita on 08.12.2026.
//

#include "random_module.h"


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

static void crash() {
    // TODO Remove this
    const volatile uint64_t a = 1;
    const volatile uint64_t b = 0;
    volatile uint64_t c = a / b;
}


bool random_module_next_secure(uint64_t *output) { // TODO amd64-only code
    crash();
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