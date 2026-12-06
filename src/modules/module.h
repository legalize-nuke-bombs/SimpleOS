//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MODULE_H
#define SIMPLEOS_MODULE_H

struct module_vtable {
    const char* name;
    void (*on_create)();
    void (*on_destroy)();
    void (*on_start)();
    void (*on_stop)();
    void (*on_tick)();
};

struct module {
    const struct module_vtable *vtable;
};

struct module* module_create(struct module *this, const struct module_vtable *vtable);
void module_destroy(const struct module *this);

void module_start(const struct module *this);
void module_stop(const struct module *this);

void module_tick(const struct module *this);
bool module_is_tickable(const struct module *this);

const char* module_get_name(const struct module *this);

#endif //SIMPLEOS_MODULE_H
