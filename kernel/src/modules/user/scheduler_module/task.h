//
// Created by nikita on 19.12.2026.
//

#pragma once

#include <shared/types.h>
#include <shared/elf/elf.h>
#include <kernel/task/task_state.h>
#include <kernel/task/task_representation.h>
#include "task_files.h"
#include "task_memory.h"
#include "task_args.h"
#include "input_queue.h"
#include "child_records.h"
#include <kernel/api.h>


struct task {
    uint64_t pid;
    uint64_t parent_pid;
    char name[TASK_NAME_SIZE];
    enum task_state state;
    uint64_t wake_ns;

    struct elf_image image;
    const char *trusted_name;

    void *stack;
    uint64_t stack_size;
    void *frame;
    void *fpu_state;

    task_files files;
    task_memory memory;
    task_args args;
    input_queue input;
    child_records children;

    int64_t exit_code;
};

bool task_create(struct task *this, const char *name, struct elf_image *image, const char *trusted_name, const api *api, uint64_t user_args_num, const char **user_args, task_execute_error *error);
task_representation task_get_representation(const struct task *this);
void task_destroy(struct task *this);
void task_save_state(struct task *this, void *interrupted_frame);
void* task_prepare_restore(struct task *this);
