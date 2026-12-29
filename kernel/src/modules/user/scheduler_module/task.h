//
// Created by nikita on 19.12.2026.
//

#pragma once

#include <shared/types.h>
#include <shared/elf/elf.h>
#include <kernel/task_state.h>
#include "task_files.h"
#include "task_memory.h"
#include "child_records.h"
#include <kernel/api.h>

#define TASK_NAME_SIZE 64

struct task {
    uint64_t pid;
    uint64_t parent_pid;
    char name[TASK_NAME_SIZE];
    enum task_state state;

    struct elf_image image;
    const char *trusted_name;

    void *stack;
    uint64_t stack_size;
    void *frame;
    void *fpu_state;

    task_files files;
    task_memory memory;
    child_records children;

    uint64_t args_num;
    char **args;

    int64_t exit_code;
};

bool task_create(struct task *this, const char *name, struct elf_image *image, const char *trusted_name, file_handle stdout, file_handle stderr, const api *api, uint64_t user_args_num, const char **user_args, task_execute_error *error);
void task_destroy_full(struct task *this);
void task_save_state(struct task *this, void *interrupted_frame);
void* task_prepare_restore(struct task *this);
