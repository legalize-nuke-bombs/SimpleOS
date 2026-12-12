//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MODULE_H
#define SIMPLEOS_MODULE_H

#include "../lib/types.h"

struct module_vtable;

struct module_vtable {
    const char* name;
    const void * const *deps;
    uint32_t deps_count;
    void (*on_create)();
    void (*on_destroy)();
    void (*on_start)();
    void (*on_stop)();
};

#define MODULE_DEPS(...) \
    .deps = (const void *[]){ __VA_ARGS__ }, \
    .deps_count = (sizeof((const void *[]){ __VA_ARGS__ }) / sizeof(const void *))

struct module {
    const struct module_vtable *vtable;
};

void module_create(struct module *this, const struct module_vtable *vtable);
void module_destroy(const struct module *this);

void module_start(const struct module *this);
void module_stop(const struct module *this);

const char* module_get_name(const struct module *this);

#endif //SIMPLEOS_MODULE_H
