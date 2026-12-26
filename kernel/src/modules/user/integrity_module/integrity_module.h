//
// Created by nikita on 19.12.2026.
//

#pragma once

#include "modules/user_module.h"

extern const struct user_module_vtable integrity_module_vtable;
extern struct integrity_module integrity_module;

const char *integrity_module_check(const void *content, uint64_t content_size);
