#include "task_context.h"
#include <shared/cpu.h>
#include <shared/memory.h>

#define TASK_CONTEXT_INITIAL_RFLAGS 0x202
#define TASK_CONTEXT_STACK_ALIGNMENT 16

struct task_initial_context {
    struct task_context context;
    uint64_t return_address;
};

_Static_assert(sizeof(struct task_context) == 144, "Invalid task context size");
_Static_assert(__builtin_offsetof(struct task_context, rip) == 120, "Invalid task context RIP offset");
_Static_assert(__builtin_offsetof(struct task_context, cs) == 128, "Invalid task context CS offset");
_Static_assert(__builtin_offsetof(struct task_context, rflags) == 136, "Invalid task context RFLAGS offset");
_Static_assert(sizeof(struct task_initial_context) == 152, "Invalid initial task context size");

struct task_context *task_context_initialize(void *stack, const uint64_t stack_size, const uint64_t entry, const uint64_t return_address, const void *args, const uint64_t args_size) {
    if (stack == NULL || entry == 0 || return_address == 0 || (args == NULL && args_size > 0)) {
        return NULL;
    }

    const uint64_t stack_begin = (uint64_t)stack;
    if (stack_size > (uint64_t)-1 - stack_begin) {
        return NULL;
    }

    const uint64_t stack_end = stack_begin + stack_size;
    const uint64_t stack_top = stack_end & ~(TASK_CONTEXT_STACK_ALIGNMENT - 1);
    if (stack_top < stack_begin || args_size > (uint64_t)-1 - (TASK_CONTEXT_STACK_ALIGNMENT - 1)) {
        return NULL;
    }

    const uint64_t args_storage_size = (args_size + TASK_CONTEXT_STACK_ALIGNMENT - 1) & ~(TASK_CONTEXT_STACK_ALIGNMENT - 1);
    const uint64_t available = stack_top - stack_begin;
    if (args_storage_size > available || sizeof(struct task_initial_context) > available - args_storage_size) {
        return NULL;
    }

    const uint64_t args_address = stack_top - args_storage_size;
    struct task_initial_context *initial = (void*)(args_address - sizeof(struct task_initial_context));
    *initial = (struct task_initial_context){0};

    if (args_size > 0) {
        memcpy((void*)args_address, args, args_size);
    }

    initial->context.rdi = args_size > 0 ? args_address : 0;
    initial->context.rip = entry;
    initial->context.cs = cpu_code_selector();
    initial->context.rflags = TASK_CONTEXT_INITIAL_RFLAGS;
    initial->return_address = return_address;
    return &initial->context;
}
