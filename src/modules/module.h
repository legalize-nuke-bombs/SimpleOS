//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MODULE_H
#define SIMPLEOS_MODULE_H

struct module_vtable {
    const char* name;
    void (*on_create)();
    void (*on_destroy)();
};

struct module {
    const struct module_vtable *vtable;
};

struct module* module_create(struct module *module, const struct module_vtable *vtable);
void module_destroy(const struct module *module);

#endif //SIMPLEOS_MODULE_H
