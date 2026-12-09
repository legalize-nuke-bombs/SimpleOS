//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
#define SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H

#include "../../module.h"
#include "../../../lib/saction.h"
#include "../../../lib/types.h"
#include "interruption_code.h"

extern const struct module_vtable interruption_handler_module_vtable;
extern struct interruption_handler_module interruption_handler_module;

struct interruption_handler_args {
    enum interruption_code code; // CPU vector number, 0-255.
    bool has_error_code;         // Distinguishes a hardware error code of 0 from no error code.
    uint64_t error_code;         // Meaningful only when has_error_code is true.
};
// Registers the single high-level callback owned by this vector. Returns false if the slot is occupied.
bool interruption_handler_module_set_custom_handler(enum interruption_code code, void (*f)(const struct interruption_handler_args *args));

#endif //SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
