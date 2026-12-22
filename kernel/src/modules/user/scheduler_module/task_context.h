#ifndef SIMPLEOS_TASK_CONTEXT_H
#define SIMPLEOS_TASK_CONTEXT_H

#include <shared/types.h>
#include "task_start_args.h"

#define TASK_STACK_ALIGNMENT 16

// The assembly IRQ0 entry restores these registers and RFLAGS before returning through RIP in ring0.
struct task_context {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rbp;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    // Used only by the synthetic first entry; IRQ0 does not write this field.
    uint64_t return_address;
};

struct task_context *task_context_create(void *stack, uint64_t stack_size, uint64_t entry, uint64_t return_address, const struct task_start_args *start_args);

#endif //SIMPLEOS_TASK_CONTEXT_H
