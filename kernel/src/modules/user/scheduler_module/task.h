//
// Created by nikita on 19.12.2026.
//

#pragma once

#include <shared/types.h>
#include <shared/elf/elf.h>
#include "task_state.h"
#include "task_resources.h"
#include "api.h"
#include "modules/user/integrity_module/integrity_result.h"
#include "events/event_queue.h"

struct task {
    uint64_t pid;
    char *name;
    enum task_state state;

    struct elf_image image;
    struct integrity_result integrity_result;

    void *stack;
    uint64_t stack_size;
    void *frame;
    void *fpu_state;

    struct task_resources resources;
    event_queue event_queue;

    file_handle stdout; // Missing handles discard writes.

    uint64_t args_num;
    char** args;

    int64_t exit_code;
};

// TODO порядки пиздец странные
bool task_create(struct task *this, uint64_t pid, const char* name, file_handle stdout, struct elf_image image, struct integrity_result integrity_result, const api *api, uint64_t args_num, const char **args);
void task_destroy(struct task *this);
void task_save_state(struct task *this, void *interrupted_frame);
void* task_prepare_restore(struct task *this);
