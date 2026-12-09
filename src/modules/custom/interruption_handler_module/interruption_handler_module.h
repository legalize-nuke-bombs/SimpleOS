//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
#define SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H

#include "../../module.h"
#include "../../../lib/saction.h"
#include "interruption_code.h"

extern const struct module_vtable interruption_handler_module_vtable;
extern struct interruption_handler_module interruption_handler_module;

struct interruption_handler_module_callback_context {
    enum interruption_code code;
};
bool interruption_handler_module_try_subscribe(enum interruption_code code, void *listener, void (*f)(void *listener, void *context));
bool interruption_handler_module_unsubscribe(enum interruption_code code, void *listener);

#endif //SIMPLEOS_INTERRUPTION_HANDLER_MODULE_H
