#ifndef SIMPLEOS_TASK_FRAME_H
#define SIMPLEOS_TASK_FRAME_H

#include <shared/types.h>
#include "task_start_args.h"

#define TASK_STACK_ALIGNMENT 16

void *task_frame_create(void *stack, uint64_t stack_size, uint64_t entry, uint64_t return_address, const struct task_start_args *start_args);

#endif //SIMPLEOS_TASK_FRAME_H
