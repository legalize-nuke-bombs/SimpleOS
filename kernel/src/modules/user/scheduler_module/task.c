#include "task.h"
#include "task_frame.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/disk_module/disk_module.h"
#include <kernel/api.h>
#include <shared/string.h>
#include <shared/memory.h>
#include <shared/cpu.h>
#include <kernel/events/event_unreliable.h>
#include <kernel/events/event_reliable.h>


#define TASK_STACK_SIZE (64 * 1024)
#define TASK_FPU_MXCSR_OFFSET 24
#define TASK_UNRELIABLE_EVENTS_NUM 128
#define TASK_RELIABLE_EVENTS_NUM 16


static bool task_create_files(task_files *files, file_handle stdout, file_handle stderr);
static bool task_create_event_file(task_files *files, uint64_t fd, uint64_t records_num, uint64_t record_size, bool clear_on_overflow);


bool task_create(struct task *this, const uint64_t pid, const char *name, struct elf_image *image, const char *trusted_name, const file_handle stdout, const file_handle stderr, const api *api, const uint64_t user_args_num, const char **user_args) {
    if (user_args != NULL && user_args_num >= UINT64_MAX / sizeof(char *)) {
        return false;
    }
    const uint64_t args_num = (user_args != NULL ? user_args_num : 0) + 1;

    void *stack = heap_module_allocate(TASK_STACK_SIZE);
    char *copied_name = NULL;
    char **copied_args = NULL;

    if (stack == NULL) {
        return false;
    }

    if (name == NULL) {
        name = "(null)";
    }
    copied_name = strdup(name, heap_module_allocate);
    if (copied_name == NULL) {
        goto fail;
    }

    copied_args = heap_module_allocate0(args_num * sizeof(char *));
    if (copied_args == NULL) {
        goto fail;
    }
    copied_args[0] = strdup(copied_name, heap_module_allocate);
    if (copied_args[0] == NULL) {
        goto fail;
    }

    for (uint64_t i = 1; i < args_num; i++) {
        if (user_args[i - 1] == NULL) {
            continue;
        }
        copied_args[i] = strdup(user_args[i - 1], heap_module_allocate);
        if (copied_args[i] == NULL) {
            goto fail;
        }
    }

    const uint64_t fpu_state_address = ((uint64_t)stack + TASK_STACK_ALIGNMENT - 1) / TASK_STACK_ALIGNMENT * TASK_STACK_ALIGNMENT;
    void *fpu_state = (void*)fpu_state_address;
    memset(fpu_state, 0, CPU_FPU_STATE_SIZE);
    *(uint16_t*)fpu_state = 0x037F;
    *(uint32_t*)((uint8_t*)fpu_state + TASK_FPU_MXCSR_OFFSET) = 0x1F80;

    const struct task_start_args start_args = {
        .magic = TASK_START_ARGS_MAGIC,
        .version = TASK_START_ARGS_VERSION,
        .api = api,
        .args_num = args_num,
        .args = (const char**)copied_args,
    };
    const uint64_t entry = (uint64_t)elf_image_entry(image);
    void *frame_stack = (void*)(fpu_state_address + CPU_FPU_STATE_SIZE);
    const uint64_t frame_stack_size = TASK_STACK_SIZE - ((uint64_t)frame_stack - (uint64_t)stack);
    void *frame = task_frame_create(frame_stack, frame_stack_size, entry, &start_args);
    if (frame == NULL) {
        goto fail;
    }

    task_files files;
    if (!task_create_files(&files, stdout, stderr)) {
        goto fail;
    }
    task_memory memory;
    task_memory_create(&memory);

    *this = (struct task) {
        .pid = pid,
        .name = copied_name,
        .state = task_state_created,
        .trusted_name = trusted_name,
        .stack = stack,
        .stack_size = TASK_STACK_SIZE,
        .frame = frame,
        .fpu_state = fpu_state,
        .files = files,
        .memory = memory,
        .args_num = args_num,
        .args = copied_args,
    };
    elf_image_move(&this->image, image);
    return true;

fail:
    if (copied_args != NULL) {
        for (uint64_t i = 0; i < args_num; i++) {
            if (copied_args[i] != NULL) {
                heap_module_free(copied_args[i]);
            }
        }
        heap_module_free(copied_args);
    }
    if (copied_name != NULL) {
        heap_module_free(copied_name);
    }
    heap_module_free(stack);
    return false;
}

task_representation task_get_representation(const struct task *this) {
    return (task_representation){
        .pid = this->pid,
        .name = this->name,
        .trusted_name = this->trusted_name,
        .state = this->state,
        .exit_code = this->exit_code,
    };
}

void task_destroy_full(struct task *this) {
    task_files_destroy(&this->files);
    task_memory_destroy(&this->memory);

    if (this->name != NULL) {
        heap_module_free(this->name);
        this->name = NULL;
    }

    if (this->args != NULL) {
        for (uint64_t i = 0; i < this->args_num; i++) {
            if (this->args[i] != NULL) {
                heap_module_free(this->args[i]);
            }
        }
        heap_module_free(this->args);
        this->args = NULL;
        this->args_num = 0;
    }

    if (this->stack != NULL) {
        heap_module_free(this->stack);
        this->stack = NULL;
        this->stack_size = 0;
        this->frame = NULL;
        this->fpu_state = NULL;
    }

    elf_image_destroy(&this->image);
}

void task_destroy_tombstone(struct task *this, struct task_tombstone *tombstone) {
    *tombstone = (struct task_tombstone){
        .pid = this->pid,
        .name = this->name,
        .trusted_name = this->trusted_name,
        .exit_code = this->exit_code,
    };
    this->name = NULL;
    task_destroy_full(this);
}

void task_save_state(struct task *this, void *interrupted_frame) {
    this->frame = interrupted_frame;
    cpu_fpu_save(this->fpu_state);
}
void* task_prepare_restore(struct task *this) {
    cpu_fpu_restore(this->fpu_state);
    return this->frame;
}


static bool task_create_files(task_files *files, const file_handle stdout, const file_handle stderr) {
    task_files_create(files);
    if ((stdout != FILE_HANDLE_INVALID && !task_files_install(files, FD_STDOUT, stdout)) ||
        (stderr != FILE_HANDLE_INVALID && !task_files_install(files, FD_STDERR, stderr)) ||
        !task_create_event_file(files, FD_EVENT_UNRELIABLE, TASK_UNRELIABLE_EVENTS_NUM, sizeof(event_unreliable), true) ||
        !task_create_event_file(files, FD_EVENT_RELIABLE, TASK_RELIABLE_EVENTS_NUM, sizeof(event_reliable), false)) {
        goto fail;
    }
    return true;

fail:
    task_files_destroy(files);
    return false;
}
static bool task_create_event_file(task_files *files, const uint64_t fd, const uint64_t records_num, const uint64_t record_size, const bool clear_on_overflow) {
    const file_mode event_mode = {
        .access = file_access_read_write,
        .existence = file_must_be_new,
        .handle = {
            .has_max_size = true,
            .max_size = records_num * record_size,
            .clear_on_overflow = clear_on_overflow,
            .has_record_size = true,
            .record_size = record_size,
        },
    };
    const file_handle event_file = disk_module_file_open("B:/tmp", event_mode);
    if (event_file == FILE_HANDLE_INVALID) {
        return false;
    }
    const bool installed = task_files_install(files, fd, event_file);
    disk_module_file_close(event_file);
    return installed;
}
