#include "task_frame.h"
#include <shared/cpu.h>
#include <shared/limits.h>
#include <shared/memory.h>


#define TASK_CONTEXT_INITIAL_RFLAGS 0x202


// Ordinary temporary C values used to construct the first frame.
struct task_register_values {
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
    uint64_t return_address;
};

// Raw stack slots consumed by the common interrupt return.
// Every real frame has an error/dummy slot before rip; only the first frame also has return_address.
enum task_frame_slot {
    task_frame_r15,
    task_frame_r14,
    task_frame_r13,
    task_frame_r12,
    task_frame_r11,
    task_frame_r10,
    task_frame_r9,
    task_frame_r8,
    task_frame_rbp,
    task_frame_rdi,
    task_frame_rsi,
    task_frame_rdx,
    task_frame_rcx,
    task_frame_rbx,
    task_frame_rax,
    task_frame_error,
    task_frame_rip,
    task_frame_cs,
    task_frame_rflags,
    task_frame_return_address,
    task_frame_slots_num,
};

_Static_assert(task_frame_error * sizeof(uint64_t) == 120, "Invalid task frame error offset");
_Static_assert(task_frame_rip * sizeof(uint64_t) == 128, "Invalid task frame RIP offset");
_Static_assert(task_frame_cs * sizeof(uint64_t) == 136, "Invalid task frame CS offset");
_Static_assert(task_frame_rflags * sizeof(uint64_t) == 144, "Invalid task frame RFLAGS offset");
_Static_assert(task_frame_return_address * sizeof(uint64_t) == 152, "Invalid task frame return address offset");


static void task_frame_write(void *frame, const struct task_register_values *values) {
    uint64_t *slots = frame;
    slots[task_frame_r15] = values->r15;
    slots[task_frame_r14] = values->r14;
    slots[task_frame_r13] = values->r13;
    slots[task_frame_r12] = values->r12;
    slots[task_frame_r11] = values->r11;
    slots[task_frame_r10] = values->r10;
    slots[task_frame_r9] = values->r9;
    slots[task_frame_r8] = values->r8;
    slots[task_frame_rbp] = values->rbp;
    slots[task_frame_rdi] = values->rdi;
    slots[task_frame_rsi] = values->rsi;
    slots[task_frame_rdx] = values->rdx;
    slots[task_frame_rcx] = values->rcx;
    slots[task_frame_rbx] = values->rbx;
    slots[task_frame_rax] = values->rax;
    slots[task_frame_error] = 0;
    slots[task_frame_rip] = values->rip;
    slots[task_frame_cs] = values->cs;
    slots[task_frame_rflags] = values->rflags;
    slots[task_frame_return_address] = values->return_address;
}


void *task_frame_create(void *stack, const uint64_t stack_size, const uint64_t entry, const struct task_start_args *start_args) {
    if (stack == NULL || entry == 0 || start_args == NULL) {
        return NULL;
    }

    const uint64_t stack_begin = (uint64_t)stack;
    if (stack_size > UINT64_MAX - stack_begin) {
        return NULL;
    }

    const uint64_t stack_end = stack_begin + stack_size;
    const uint64_t stack_top = stack_end / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    const uint64_t initial_frame_size = task_frame_slots_num * sizeof(uint64_t);
    const uint64_t start_args_size = (sizeof(*start_args) + TASK_STACK_ALIGNMENT - 1) / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    if (stack_top < stack_begin || stack_top - stack_begin < start_args_size + initial_frame_size) {
        return NULL;
    }

    const uint64_t start_args_address = stack_top - start_args_size;
    void *frame = (void*)(start_args_address - initial_frame_size);
    const struct task_register_values values = {
        .rdi = start_args_address,
        .rip = entry,
        .cs = cpu_code_selector(),
        .rflags = TASK_CONTEXT_INITIAL_RFLAGS,
    };
    memset((void*)start_args_address, 0, start_args_size);
    memcpy((void*)start_args_address, start_args, sizeof(*start_args));
    task_frame_write(frame, &values);
    return frame;
}


struct task_start_args* task_frame_start_args(void *frame) {
    return frame == NULL ? NULL : (struct task_start_args*)((uint8_t*)frame + task_frame_slots_num * sizeof(uint64_t));
}
