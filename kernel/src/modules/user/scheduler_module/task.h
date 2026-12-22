//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_H
#define SIMPLEOS_TASK_H

#include <shared/types.h>
#include <shared/elf/elf.h>
#include "task_state.h"
#include "task_context.h"
#include "modules/user/integrity_module/integrity_result.h"

struct task {
    uint64_t pid;
    char *name;
    struct elf_image image;
    enum task_state state;
    struct integrity_result integrity_result;
    uint64_t args_num; char** args;
    void *stack; uint64_t stack_size;
    struct task_context *context;
    void *fpu_state;
    bool started;

    int64_t exit_code; bool exit_code_passed;
};

bool task_create(struct task *this, uint64_t pid, const char* name, struct elf_image image, struct integrity_result integrity_result, uint64_t args_num, const char **args);
void task_destroy(struct task *this);
void task_save_fpu(struct task *this);
void task_restore_fpu(struct task *this);

#endif //SIMPLEOS_TASK_H
