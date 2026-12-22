//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
#define SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H

#include "modules/core_module.h"
#include <shared/types.h>
#include "interruption_code.h"

extern const struct core_module_vtable interruption_handler_module_vtable;
extern struct interruption_handler_module interruption_handler_module;

struct interruption_handler_args {
    enum interruption_code code; // CPU vector number, 0-255.
    bool has_error_code;         // Distinguishes a hardware error code of 0 from no error code.
    uint64_t error_code;         // Meaningful only when has_error_code is true.
    void *interrupted_context;   // Saved register frame for preemptible entries, NULL for ordinary entries.
    void **next_context;         // IRQ0 subscribers may replace the frame consumed by the final return.
    bool *next_context_is_initial;
};

bool interruption_handler_module_set_custom_handler(enum interruption_code code, void (*f)(const struct interruption_handler_args *args));
bool interruption_handler_module_drop_custom_handler(enum interruption_code code, void (*f)(const struct interruption_handler_args *args));

uint64_t interruption_handler_module_calls_count(enum interruption_code code);

#endif //SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
