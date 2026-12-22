//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_CONFIG_MODULE_H
#define SIMPLEOS_CONFIG_MODULE_H

#include "modules/user_module.h"

extern const struct user_module_vtable config_module_vtable;
extern struct config_module config_module;

typedef enum {
    setting_status_ok,
    setting_status_not_found,
    setting_status_type_error
} setting_status;

setting_status config_module_get_bool(const char* key, bool fallback, bool *output);

setting_status config_module_get_u64(const char* key, uint64_t fallback, uint64_t *output);

setting_status config_module_get_string(const char* key, const char* fallback, const char **output);

#endif //SIMPLEOS_CONFIG_MODULE_H
