#include "task_context.h"
#include <shared/cpu.h>
#include <shared/limits.h>
#include <shared/memory.h>

#define TASK_CONTEXT_INITIAL_RFLAGS 0x202
#define TASK_CONTEXT_STACK_ALIGNMENT 16

_Static_assert(sizeof(struct task_context) == 152, "Invalid task context size");
_Static_assert(__builtin_offsetof(struct task_context, rip) == 120, "Invalid task context RIP offset");
_Static_assert(__builtin_offsetof(struct task_context, cs) == 128, "Invalid task context CS offset");
_Static_assert(__builtin_offsetof(struct task_context, rflags) == 136, "Invalid task context RFLAGS offset");
_Static_assert(__builtin_offsetof(struct task_context, return_address) == 144, "Invalid task context return address offset");
_Static_assert(sizeof(struct task_start_args) % TASK_CONTEXT_STACK_ALIGNMENT == 0, "Invalid task start arguments size");

struct task_context *task_context_create(void *stack, const uint64_t stack_size, const uint64_t entry, const uint64_t return_address, const struct task_start_args *start_args) {
    if (stack == NULL || entry == 0 || return_address == 0 || start_args == NULL) {
        return NULL;
    }

    const uint64_t stack_begin = (uint64_t)stack;
    if (stack_size > UINT64_MAX - stack_begin) {
        return NULL;
    }

    const uint64_t stack_end = stack_begin + stack_size;
    const uint64_t stack_top = stack_end / TASK_CONTEXT_STACK_ALIGNMENT * TASK_CONTEXT_STACK_ALIGNMENT;
    if (stack_top < stack_begin || stack_top - stack_begin < sizeof(struct task_context) + sizeof(*start_args)) {
        return NULL;
    }

    const uint64_t start_args_address = stack_top - sizeof(*start_args);
    struct task_context *context = (void*)(start_args_address - sizeof(*context));
    *context = (struct task_context){0};
    memcpy((void*)start_args_address, start_args, sizeof(*start_args));

    context->rdi = start_args_address;
    context->rip = entry;
    context->cs = cpu_code_selector();
    context->rflags = TASK_CONTEXT_INITIAL_RFLAGS;
    context->return_address = return_address;
    return context;
}
