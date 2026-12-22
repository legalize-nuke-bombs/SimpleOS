#include "task.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/core/api_module/api_module.h"
#include <shared/string.h>
#include <shared/memory.h>

#define TASK_STACK_SIZE (64 * 1024)
#define TASK_FPU_STATE_SIZE 512
#define TASK_FPU_MXCSR_OFFSET 24

__attribute__((naked)) static void task_return() {
    __asm__ volatile("sti; 1: hlt; jmp 1b");
}

bool task_create(struct task *this, const uint64_t pid, const char *name, const struct elf_image image, const struct integrity_result integrity_result, const uint64_t args_num, const char** args) {
    void *stack = MALLOC(TASK_STACK_SIZE);
    char *copied_name = NULL;
    char **copied_args = NULL;

    if (stack == NULL) {
        return false;
    }

    if (name != NULL) {
        copied_name = strdup(name, heap_module_allocate);
        if (copied_name == NULL) {
            goto fail;
        }
    }

    if (args_num > 0 && args != NULL) {
        copied_args = CALLOC(args_num * sizeof(char*));
        if (copied_args == NULL) {
            goto fail;
        }

        for (uint64_t i = 0; i < args_num; i++) {
            if (args[i] == NULL) {
                continue;
            }
            copied_args[i] = strdup(args[i], heap_module_allocate);
            if (copied_args[i] == NULL) {
                goto fail;
            }
        }
    }

    const uint64_t fpu_state_address = ((uint64_t)stack + TASK_STACK_ALIGNMENT - 1) / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    void *fpu_state = (void*)fpu_state_address;
    memset(fpu_state, 0, TASK_FPU_STATE_SIZE);
    *(uint16_t*)fpu_state = 0x037F;
    *(uint32_t*)((uint8_t*)fpu_state + TASK_FPU_MXCSR_OFFSET) = 0x1F80;

    const struct task_start_args start_args = {
        .magick = TASK_START_ARGS_MAGIC,
        .version = TASK_START_ARGS_VERSION,
        .pid = pid,
        .api = api_module_get_api(),
        .args_num = copied_args != NULL ? args_num : 0,
        .args = (const char**)copied_args,
    };
    const uint64_t entry = (uint64_t)(image.memory + (image.entry - image.min_vaddr));
    void *context_stack = (void*)(fpu_state_address + TASK_FPU_STATE_SIZE);
    const uint64_t context_stack_size = TASK_STACK_SIZE - ((uint64_t)context_stack - (uint64_t)stack);
    struct task_context *context = task_context_create(context_stack, context_stack_size, entry, (uint64_t)task_return, &start_args);
    if (context == NULL) {
        goto fail;
    }

    *this = (struct task) {
        .pid = pid,
        .name = copied_name,
        .image = image,
        .state = task_state_ready,
        .integrity_result = integrity_result,
        .args_num = copied_args != NULL ? args_num : 0,
        .args = copied_args,
        .stack = stack,
        .stack_size = TASK_STACK_SIZE,
        .context = context,
        .fpu_state = fpu_state,
    };
    return true;

fail:
    if (copied_args != NULL) {
        for (uint64_t i = 0; i < args_num; i++) {
            if (copied_args[i] != NULL) {
                FREE(copied_args[i]);
            }
        }
        FREE(copied_args);
    }
    if (copied_name != NULL) {
        FREE(copied_name);
    }
    FREE(stack);
    return false;
}

void task_destroy(struct task *this) {
    if (this->name != NULL) {
        FREE(this->name);
        this->name = NULL;
    }

    if (this->args != NULL) {
        for (uint64_t i = 0; i < this->args_num; i++) {
            if (this->args[i] != NULL) {
                FREE(this->args[i]);
            }
        }
        FREE(this->args);
        this->args = NULL;
        this->args_num = 0;
    }

    if (this->stack != NULL) {
        FREE(this->stack);
        this->stack = NULL;
        this->stack_size = 0;
        this->context = NULL;
        this->fpu_state = NULL;
    }

    elf_image_destroy(&this->image);
}

void task_save_fpu(struct task *this) {
    __asm__ volatile("fxsave64 %0" : "=m"(*(uint8_t (*)[TASK_FPU_STATE_SIZE])this->fpu_state) : : "memory");
}
void task_restore_fpu(struct task *this) {
    __asm__ volatile("fxrstor64 %0" : : "m"(*(uint8_t (*)[TASK_FPU_STATE_SIZE])this->fpu_state) : "memory");
}
