#include "task.h"
#include "task_frame.h"
#include "service_registry.h"
#include "tab_registry.h"
#include "port_registry.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/disk_module/disk_module.h"
#include <kernel/api.h>
#include <kernel/file_descriptor.h>
#include <shared/cpu.h>
#include <kernel/input/input_event.h>
#include <kernel/file_offer_inbox.h>


#define TASK_STACK_SIZE (64 * 1024)
#define TASK_INPUT_RECORDS_NUM 128
#define TASK_FILE_OFFER_INBOX_RECORDS_NUM 16


static void task_set_name(struct task *this, const char *name);
static bool task_create_files(task_files *files);
static bool task_create_record_pipe(task_files *files, uint64_t fd, uint64_t records_num, uint64_t record_size, bool clear_on_overflow);


bool task_create(struct task *this, const char *name, struct elf_image *image, const char *trusted_name, const uint64_t stdout_pid, const uint64_t stderr_pid, const api *api, const uint64_t user_args_num, const char **user_args, task_execute_error *error) {
    *this = (struct task){
        .state = task_state_created,
        .trusted_name = trusted_name,
    };
    task_files_create(&this->files);
    task_memory_create(&this->memory);
    child_records_create(&this->children);
    elf_image_move(&this->image, image);

    task_execute_error failure;
    if (!task_args_create(&this->args, name, user_args_num, user_args, &failure)) {
        goto fail;
    }
    task_set_name(this, this->args.values[0]);

    this->stack = heap_module_allocate(TASK_STACK_SIZE);
    if (this->stack == NULL) {
        failure = task_execute_error_memory_error;
        goto fail;
    }
    this->stack_size = TASK_STACK_SIZE;

    const uint64_t fpu_state_address = ((uint64_t)this->stack + CPU_FPU_ALIGNMENT - 1) / CPU_FPU_ALIGNMENT * CPU_FPU_ALIGNMENT;
    this->fpu_state = (void*)fpu_state_address;
    cpu_fpu_init_default(this->fpu_state);

    const struct task_start_args start_args = {
        .magic = TASK_START_ARGS_MAGIC,
        .version = TASK_START_ARGS_VERSION,
        .api = api,
        .args_num = this->args.count,
        .args = this->args.values,
        .stdout_pid = stdout_pid,
        .stderr_pid = stderr_pid,
    };
    const uint64_t entry = (uint64_t)elf_image_entry(&this->image);
    void *frame_stack = (void*)(fpu_state_address + CPU_FPU_STATE_SIZE);
    const uint64_t frame_stack_size = TASK_STACK_SIZE - ((uint64_t)frame_stack - (uint64_t)this->stack);
    this->frame = task_frame_create(frame_stack, frame_stack_size, entry, &start_args);
    if (this->frame == NULL) {
        failure = task_execute_error_invalid_image;
        goto fail;
    }

    if (!task_create_files(&this->files)) {
        failure = task_execute_error_memory_error;
        goto fail;
    }
    return true;

fail:
    task_destroy(this);
    *error = failure;
    return false;
}

void task_destroy(struct task *this) {
    port_registry_destroy_task(this->pid);
    tab_registry_release_all(this->pid);
    service_registry_release(this->pid);
    task_files_destroy(&this->files);
    task_memory_destroy(&this->memory);
    child_records_destroy(&this->children);
    task_args_destroy(&this->args);

    if (this->stack) {
        heap_module_free(this->stack);
        this->stack = NULL;
    }
    this->stack_size = 0;
    this->frame = NULL;
    this->fpu_state = NULL;
    this->trusted_name = NULL;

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


static void task_set_name(struct task *this, const char *name) {
    uint64_t i = 0;
    while (i + 1 < TASK_NAME_SIZE && name[i]) {
        this->name[i] = name[i];
        i++;
    }
    this->name[i] = '\0';
}
static bool task_create_files(task_files *files) {
    if (!task_create_record_pipe(files, FD_INPUT, TASK_INPUT_RECORDS_NUM, sizeof(input_event), true) ||
        !task_create_record_pipe(files, FD_FILE_OFFER_INBOX, TASK_FILE_OFFER_INBOX_RECORDS_NUM, sizeof(file_offer_inbox_entry), false)) {
        return false;
    }
    return true;
}
static bool task_create_record_pipe(task_files *files, const uint64_t fd, const uint64_t records_num, const uint64_t record_size, const bool clear_on_overflow) {
    const file_mode pipe_mode = {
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
    const file_handle pipe_file = disk_module_file_open("B:/tmp", pipe_mode);
    if (pipe_file == FILE_HANDLE_INVALID) {
        return false;
    }
    const bool installed = task_files_install(files, fd, pipe_file);
    disk_module_file_close(pipe_file);
    return installed;
}
