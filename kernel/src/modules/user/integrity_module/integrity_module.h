//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_INTEGRITY_MODULE_H
#define SIMPLEOS_INTEGRITY_MODULE_H

#include "modules/user_module.h"
#include "integrity_result.h"

extern const struct user_module_vtable integrity_module_vtable;
extern struct integrity_module integrity_module;

struct integrity_result integrity_module_check(const void *content, uint64_t content_size);

#endif //SIMPLEOS_INTEGRITY_MODULE_H
