#pragma once

#include <shared/types.h>
#include <kernel/task/task_start_args.h>

#define TASK_STACK_ALIGNMENT 16

void *task_frame_create(void *stack, uint64_t stack_size, uint64_t entry, const struct task_start_args *start_args);
struct task_start_args* task_frame_start_args(void *frame);
