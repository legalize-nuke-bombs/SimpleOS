//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_H
#define SIMPLEOS_TASK_H

#include "task_state.h"
#include "../../../lib/types.h"
#include "../../../lib/elf/elf.h"

struct task {
    enum task_state state;
    uint64_t pid;
    struct elf_image image;
};

void task_create(struct task *this, uint64_t pid, struct elf_image image);
void task_destroy(struct task *this);

#endif //SIMPLEOS_TASK_H
