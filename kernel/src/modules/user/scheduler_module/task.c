#include "task.h"
#include "task_frame.h"
#include "service_registry.h"
#include "tab_registry.h"
#include "file_offers.h"
#include "modules/user/heap_module/heap_module.h"
#include <kernel/api.h>
#include <shared/cpu.h>
#include <shared/memory.h>


#define TASK_STACK_SIZE (256 * 1024)


static bool task_set_name(struct task *this, const char *name);


bool task_create(struct task *this, const char *name, struct elf_image *image, const char *trusted_name, const api *api, const uint64_t user_args_num, const char **user_args, task_execute_error *error) {
    *this = (struct task){
        .state = task_state_created,
        .trusted_name = trusted_name,
    };
    task_files_create(&this->files);
    task_memory_create(&this->memory);
    child_records_create(&this->children);
    input_queue_create(&this->input);
    elf_image_move(&this->image, image);

    task_execute_error failure;
    if (!task_args_create(&this->args, name, user_args_num, user_args, &failure)) {
        goto fail;
    }
    if (!task_set_name(this, this->args.values[0])) {
        failure = task_execute_error_invalid_argument;
        goto fail;
    }

    this->fpu_state = heap_module_allocate(CPU_FPU_STATE_SIZE);
    if (this->fpu_state == nullptr || (uint64_t)this->fpu_state % CPU_FPU_ALIGNMENT != 0) {
        failure = task_execute_error_memory_error;
        goto fail;
    }
    cpu_fpu_init_default(this->fpu_state);

    this->stack = heap_module_allocate(TASK_STACK_SIZE);
    if (this->stack == nullptr) {
        failure = task_execute_error_memory_error;
        goto fail;
    }
    this->stack_size = TASK_STACK_SIZE;

    const struct task_start_args start_args = {
        .magic = TASK_START_ARGS_MAGIC,
        .version = TASK_START_ARGS_VERSION,
        .api = api,
        .args_num = this->args.count,
        .args = this->args.values,
    };
    const uint64_t entry = (uint64_t)elf_image_entry(&this->image);
    this->frame = task_frame_create(this->stack, this->stack_size, entry, &start_args);
    if (this->frame == nullptr) {
        failure = task_execute_error_invalid_image;
        goto fail;
    }
    return true;

fail:
    task_destroy(this);
    *error = failure;
    return false;
}

task_representation task_get_representation(const struct task *this) {
    task_representation representation = {
        .pid = this->pid,
        .parent_pid = this->parent_pid,
        .state = this->state,
        .trusted_name = this->trusted_name,
        .files_count = this->files.files_count,
        .memory_used = this->memory.memory_used,
        .image_size = this->image.allocation_size,
        .stack_size = this->stack_size,
    };
    memcpy(representation.name, this->name, TASK_NAME_SIZE);
    service_registry_copy_name(this->pid, representation.service_name);
    tab_registry_get_booked_tabs(this->pid, representation.booked_tabs);
    return representation;
}

void task_destroy(struct task *this) {
    tab_registry_release_all(this->pid);
    service_registry_release(this->pid);
    file_offers_destroy_task(this->pid);
    task_files_destroy(&this->files);
    task_memory_destroy(&this->memory);
    child_records_destroy(&this->children);
    input_queue_destroy(&this->input);
    task_args_destroy(&this->args);

    if (this->stack) {
        heap_module_free(this->stack);
        this->stack = nullptr;
    }
    if (this->fpu_state) {
        heap_module_free(this->fpu_state);
        this->fpu_state = nullptr;
    }
    this->stack_size = 0;
    this->frame = nullptr;
    this->trusted_name = nullptr;

    elf_image_destroy(&this->image);
}

void task_save_state(struct task *this, void *interrupted_frame) {
    this->frame = interrupted_frame;
    cpu_fpu_save(this->fpu_state);
}
void* task_prepare_restore(struct task *this) {
    cpu_fpu_restore(this->fpu_state);
    return this->frame;
}


static bool task_set_name(struct task *this, const char *name) {
    uint64_t size = 0;
    while (size < TASK_NAME_SIZE && name[size]) {
        size++;
    }
    if (size == TASK_NAME_SIZE) {
        return false;
    }
    memcpy(this->name, name, size + 1);
    return true;
}
