#include "task_args.h"
#include <kernel/task/task_start_args.h>
#include <shared/limits.h>
#include <shared/string.h>
#include "modules/user/heap_module/heap_module.h"


static bool task_args_copy(const char *source, uint64_t *total_size, char **output, task_execute_error *error);
static bool task_args_size(const char *arg, uint64_t *size);


bool task_args_create(task_args *this, const char *name, const uint64_t user_args_num, const char **user_args, task_execute_error *error) {
    *this = (task_args){0};
    if (user_args_num > INT32_MAX - 1 || (user_args_num && user_args == NULL)) {
        *error = task_execute_error_invalid_argument;
        return false;
    }
    if (name == NULL) {
        name = "(null)";
    }

    const uint64_t count = user_args_num + 1;
    const uint64_t pointers_size = (count + 1) * sizeof(char *);
    if (pointers_size > TASK_ARGS_MAX_TOTAL_SIZE) {
        *error = task_execute_error_invalid_argument;
        return false;
    }

    this->values = heap_module_allocate0(pointers_size);
    if (this->values == NULL) {
        *error = task_execute_error_memory_error;
        return false;
    }
    this->count = count;

    uint64_t total_size = pointers_size;
    if (!task_args_copy(name, &total_size, &this->values[0], error)) {
        goto fail;
    }
    for (uint64_t i = 1; i < count; i++) {
        if (!task_args_copy(user_args[i - 1], &total_size, &this->values[i], error)) {
            goto fail;
        }
    }
    return true;

fail:
    task_args_destroy(this);
    return false;
}
void task_args_destroy(task_args *this) {
    if (this->values) {
        for (uint64_t i = 0; i < this->count; i++) {
            if (this->values[i]) {
                heap_module_free(this->values[i]);
            }
        }
        heap_module_free(this->values);
    }
    *this = (task_args){0};
}


static bool task_args_copy(const char *source, uint64_t *total_size, char **output, task_execute_error *error) {
    uint64_t size;
    if (!task_args_size(source, &size) || *total_size > TASK_ARGS_MAX_TOTAL_SIZE || size > TASK_ARGS_MAX_TOTAL_SIZE - *total_size) {
        *error = task_execute_error_invalid_argument;
        return false;
    }

    char *copy = strdup(source, heap_module_allocate);
    if (copy == NULL) {
        *error = task_execute_error_memory_error;
        return false;
    }
    *output = copy;
    *total_size += size;
    return true;
}
static bool task_args_size(const char *arg, uint64_t *size) {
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
