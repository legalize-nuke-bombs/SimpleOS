//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_SCHEDULER_MODULE_H
#define SIMPLEOS_SCHEDULER_MODULE_H

#include "../../user_module.h"
#include "../../core/api_module/api.h"
#include "../../../lib/elf/elf.h"

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

bool scheduler_module_register_task(const struct elf_image *image, const api *api);

#endif //SIMPLEOS_SCHEDULER_MODULE_H
