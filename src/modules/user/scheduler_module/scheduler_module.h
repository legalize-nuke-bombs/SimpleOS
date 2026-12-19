//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_SCHEDULER_MODULE_H
#define SIMPLEOS_SCHEDULER_MODULE_H

#include "../../user_module.h"
#include "task.h"

extern const struct user_module_vtable scheduler_module_vtable;
extern struct scheduler_module scheduler_module;

void scheduler_module_capture_task(struct elf_image image);

#endif //SIMPLEOS_SCHEDULER_MODULE_H
