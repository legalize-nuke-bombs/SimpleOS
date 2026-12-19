//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_H
#define SIMPLEOS_TASK_H

#include "../../../lib/types.h"
#include "../../../lib/elf/elf.h"
#include "task_state.h"
#include "../integrity_module/integrity_result.h"

struct task {
    uint64_t pid;
    const char *name;
    struct elf_image image;
    enum task_state state;
    struct integrity_result integrity_result;
};

void task_create(struct task *this, uint64_t pid, const char* name, struct elf_image image, struct integrity_result integrity_result);
void task_destroy(struct task *this);

#endif //SIMPLEOS_TASK_H
