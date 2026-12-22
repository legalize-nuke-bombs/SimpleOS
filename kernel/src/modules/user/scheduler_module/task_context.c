#include "task_context.h"
#include <shared/cpu.h>
#include <shared/limits.h>
#include <shared/memory.h>

#define TASK_STACK_ALIGNMENT 16
#define TASK_FPU_MXCSR_OFFSET 24
#define TASK_CONTEXT_INITIAL_RFLAGS 0x202

// Ordinary C values, not a view over the raw stack frame.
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

// These slots describe raw stack bytes produced by the IRQ0 assembly and the CPU.
// A real IRQ0 frame ends at rflags; return_address exists only in the synthetic first-entry frame.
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
    task_frame_rip,
    task_frame_cs,
    task_frame_rflags,
    task_frame_return_address,
    task_frame_slots_num,
};

_Static_assert(task_frame_rip * sizeof(uint64_t) == 120, "Invalid task frame RIP offset");
_Static_assert(task_frame_cs * sizeof(uint64_t) == 128, "Invalid task frame CS offset");
_Static_assert(task_frame_rflags * sizeof(uint64_t) == 136, "Invalid task frame RFLAGS offset");
_Static_assert(task_frame_return_address * sizeof(uint64_t) == 144, "Invalid task frame return address offset");

struct task_context {
    _Alignas(TASK_STACK_ALIGNMENT) uint8_t fpu_state[512];
    struct task_register_values values;
    void *frame;
};

_Static_assert(sizeof(struct task_context) % TASK_STACK_ALIGNMENT == 0, "Invalid task context alignment");


static void frame_read(struct task_register_values *values, const void *frame) {
    const uint64_t *slots = frame;
    values->r15 = slots[task_frame_r15];
    values->r14 = slots[task_frame_r14];
    values->r13 = slots[task_frame_r13];
    values->r12 = slots[task_frame_r12];
    values->r11 = slots[task_frame_r11];
    values->r10 = slots[task_frame_r10];
    values->r9 = slots[task_frame_r9];
    values->r8 = slots[task_frame_r8];
    values->rbp = slots[task_frame_rbp];
    values->rdi = slots[task_frame_rdi];
    values->rsi = slots[task_frame_rsi];
    values->rdx = slots[task_frame_rdx];
    values->rcx = slots[task_frame_rcx];
    values->rbx = slots[task_frame_rbx];
    values->rax = slots[task_frame_rax];
    values->rip = slots[task_frame_rip];
    values->cs = slots[task_frame_cs];
    values->rflags = slots[task_frame_rflags];
}
static void frame_write(void *frame, const struct task_register_values *values, const bool initial) {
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
    slots[task_frame_rip] = values->rip;
    slots[task_frame_cs] = values->cs;
    slots[task_frame_rflags] = values->rflags;
    if (initial) {
        slots[task_frame_return_address] = values->return_address;
    }
}


struct task_context *task_context_create(void *stack, const uint64_t stack_size, const uint64_t entry, const uint64_t return_address, const struct task_start_args *start_args) {
    if (stack == NULL || entry == 0 || return_address == 0 || start_args == NULL) {
        return NULL;
    }

    const uint64_t stack_begin = (uint64_t)stack;
    if (stack_size > UINT64_MAX - stack_begin || stack_begin > UINT64_MAX - (TASK_STACK_ALIGNMENT - 1)) {
        return NULL;
    }

    const uint64_t stack_end = stack_begin + stack_size;
    const uint64_t context_address = (stack_begin + TASK_STACK_ALIGNMENT - 1) / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    if (context_address > stack_end || stack_end - context_address < sizeof(struct task_context)) {
        return NULL;
    }

    struct task_context *context = (void*)context_address;
    const uint64_t context_end = context_address + sizeof(*context);
    const uint64_t stack_top = stack_end / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    const uint64_t initial_frame_size = task_frame_slots_num * sizeof(uint64_t);
    if (stack_top < context_end || stack_top - context_end < sizeof(*start_args) + initial_frame_size) {
        return NULL;
    }

    const uint64_t start_args_address = stack_top - sizeof(*start_args);
    context->frame = (void*)(start_args_address - initial_frame_size);
    memset(context->fpu_state, 0, sizeof(context->fpu_state));
    *(uint16_t*)context->fpu_state = 0x037F;
    *(uint32_t*)(context->fpu_state + TASK_FPU_MXCSR_OFFSET) = 0x1F80;
    context->values = (struct task_register_values){
        .rdi = start_args_address,
        .rip = entry,
        .cs = cpu_code_selector(),
        .rflags = TASK_CONTEXT_INITIAL_RFLAGS,
        .return_address = return_address,
    };
    memcpy((void*)start_args_address, start_args, sizeof(*start_args));
    frame_write(context->frame, &context->values, true);
    return context;
}

void task_context_save(struct task_context *this, void *interrupted_frame) {
    this->frame = interrupted_frame;
    frame_read(&this->values, interrupted_frame);
    __asm__ volatile("fxsave64 %0" : "=m"(*(uint8_t (*)[sizeof(this->fpu_state)])this->fpu_state) : : "memory");
}
void *task_context_prepare_resume(struct task_context *this, const bool initial) {
    frame_write(this->frame, &this->values, initial);
    __asm__ volatile("fxrstor64 %0" : : "m"(*(uint8_t (*)[sizeof(this->fpu_state)])this->fpu_state) : "memory");
    return this->frame;
}
