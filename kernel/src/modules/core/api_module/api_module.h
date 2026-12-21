//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_API_MODULE_H
#define SIMPLEOS_API_MODULE_H

#include "modules/core_module.h"
#include "kernel/api.h"

extern const struct core_module_vtable api_module_vtable;
extern struct api_module api_module;

api* api_module_get_api();

#endif //SIMPLEOS_API_MODULE_H
