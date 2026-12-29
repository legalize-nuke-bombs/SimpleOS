#include "task.h"
#include "task_frame.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/user/disk_module/disk_module.h"
#include <kernel/api.h>
#include <shared/string.h>
#include <shared/memory.h>
#include <shared/cpu.h>
#include <shared/limits.h>
#include <kernel/events/event_unreliable.h>
#include <kernel/events/event_reliable.h>


#define TASK_STACK_SIZE (64 * 1024)
#define TASK_UNRELIABLE_EVENTS_NUM 128
#define TASK_RELIABLE_EVENTS_NUM 16


static bool task_copy_args(struct task *this, const char *name, uint64_t user_args_num, const char **user_args, task_execute_error *error);
static void task_set_name(struct task *this, const char *name);
static bool task_copy_arg(const char *source, uint64_t *total_size, char **output, task_execute_error *error);
static bool task_arg_size(const char *arg, uint64_t *size);
static bool task_create_files(task_files *files, file_handle stdout, file_handle stderr);
static bool task_create_event_file(task_files *files, uint64_t fd, uint64_t records_num, uint64_t record_size, bool clear_on_overflow);


bool task_create(struct task *this, const char *name, struct elf_image *image, const char *trusted_name, const file_handle stdout, const file_handle stderr, const api *api, const uint64_t user_args_num, const char **user_args, task_execute_error *error) {
    *this = (struct task){
        .state = task_state_created,
        .trusted_name = trusted_name,
    };
    task_files_create(&this->files);
    task_memory_create(&this->memory);
    elf_image_move(&this->image, image);

    task_execute_error failure;
    if (!task_copy_args(this, name, user_args_num, user_args, &failure)) {
        goto fail;
    }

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
        .args_num = this->args_num,
        .args = this->args,
    };
    const uint64_t entry = (uint64_t)elf_image_entry(&this->image);
    void *frame_stack = (void*)(fpu_state_address + CPU_FPU_STATE_SIZE);
    const uint64_t frame_stack_size = TASK_STACK_SIZE - ((uint64_t)frame_stack - (uint64_t)this->stack);
    this->frame = task_frame_create(frame_stack, frame_stack_size, entry, &start_args);
    if (this->frame == NULL) {
        failure = task_execute_error_invalid_image;
        goto fail;
    }

    if (!task_create_files(&this->files, stdout, stderr)) {
        failure = task_execute_error_memory_error;
        goto fail;
    }
    return true;

fail:
    task_destroy_full(this);
    *error = failure;
    return false;
}

task_representation task_get_representation(const struct task *this) {
    task_representation representation = {
        .pid = this->pid,
        .trusted_name = this->trusted_name,
        .state = this->state,
        .exit_code = this->exit_code,
    };
    memcpy(representation.name, this->name, TASK_NAME_SIZE);
    return representation;
}

void task_destroy_full(struct task *this) {
    task_files_destroy(&this->files);
    task_memory_destroy(&this->memory);

    if (this->args) {
        for (uint64_t i = 0; i < this->args_num; i++) {
            if (this->args[i]) {
                heap_module_free(this->args[i]);
            }
        }
        heap_module_free(this->args);
        this->args = NULL;
        this->args_num = 0;
    }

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

void task_destroy_tombstone(struct task *this, struct task_tombstone *tombstone) {
    *tombstone = (struct task_tombstone){
        .pid = this->pid,
        .exit_code = this->exit_code,
    };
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


static bool task_copy_args(struct task *this, const char *name, const uint64_t user_args_num, const char **user_args, task_execute_error *error) {
    if (user_args_num > INT32_MAX - 1 || (user_args_num && user_args == NULL)) {
        *error = task_execute_error_invalid_argument;
        return false;
    }
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t args_num = user_args_num + 1;
    const uint64_t pointers_size = (args_num + 1) * sizeof(char *);
    if (pointers_size > TASK_ARGS_MAX_TOTAL_SIZE) {
        *error = task_execute_error_invalid_argument;
        return false;
    }

    uint64_t total_size = pointers_size;
    task_set_name(this, name);

    this->args = heap_module_allocate0(pointers_size);
    if (this->args == NULL) {
        *error = task_execute_error_memory_error;
        return false;
    }
    this->args_num = args_num;

    if (!task_copy_arg(name, &total_size, &this->args[0], error)) {
        return false;
    }
    for (uint64_t i = 1; i < args_num; i++) {
        if (!task_copy_arg(user_args[i - 1], &total_size, &this->args[i], error)) {
            return false;
        }
    }
    return true;
}
static void task_set_name(struct task *this, const char *name) {
    uint64_t i = 0;
    while (i + 1 < TASK_NAME_SIZE && name[i]) {
        this->name[i] = name[i];
        i++;
    }
    this->name[i] = '\0';
}
static bool task_copy_arg(const char *source, uint64_t *total_size, char **output, task_execute_error *error) {
    uint64_t size;
    if (!task_arg_size(source, &size) || *total_size > TASK_ARGS_MAX_TOTAL_SIZE || size > TASK_ARGS_MAX_TOTAL_SIZE - *total_size) {
        *error = task_execute_error_invalid_argument;
        return false;
    }

    char *copy = heap_module_allocate(size);
    if (copy == NULL) {
        *error = task_execute_error_memory_error;
        return false;
    }
    memcpy(copy, source, size);
    *output = copy;
    *total_size += size;
    return true;
}
static bool task_arg_size(const char *arg, uint64_t *size) {
    if (arg == NULL) {
        return false;
    }
    for (uint64_t i = 0; i < TASK_ARG_MAX_SIZE; i++) {
        if (arg[i] == '\0') {
            *size = i + 1;
            return true;
        }
    }
    return false;
}

static bool task_create_files(task_files *files, const file_handle stdout, const file_handle stderr) {
    if ((stdout != FILE_HANDLE_INVALID && !task_files_install(files, FD_STDOUT, stdout)) ||
        (stderr != FILE_HANDLE_INVALID && !task_files_install(files, FD_STDERR, stderr)) ||
        !task_create_event_file(files, FD_EVENT_UNRELIABLE, TASK_UNRELIABLE_EVENTS_NUM, sizeof(event_unreliable), true) ||
        !task_create_event_file(files, FD_EVENT_RELIABLE, TASK_RELIABLE_EVENTS_NUM, sizeof(event_reliable), false)) {
        return false;
    }
    return true;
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
