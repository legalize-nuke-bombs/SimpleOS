#ifndef SIMPLEOS_TASK_CONTEXT_H
#define SIMPLEOS_TASK_CONTEXT_H

#include <shared/types.h>
#include "task_start_args.h"

struct task_context;

struct task_context *task_context_create(void *stack, uint64_t stack_size, uint64_t entry, uint64_t return_address, const struct task_start_args *start_args);
void task_context_save(struct task_context *this, void *interrupted_frame);
void *task_context_prepare_resume(struct task_context *this, bool initial);

#endif //SIMPLEOS_TASK_CONTEXT_H
