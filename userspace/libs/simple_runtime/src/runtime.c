#include <simple_runtime.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/_initfini.h>


struct state state;


static char **runtime_copy_args(const struct task_start_args *args);


int main(int argc, char *argv[]);


_Noreturn void _start(const struct task_start_args *args) {
    if (args == nullptr || args->magic != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == nullptr) {
        __builtin_trap();
    }

    state.api = args->api;
    state.pid = args->pid;
    if (args->args == nullptr || args->args_num == 0 || args->args_num > INT32_MAX) {
        _exit(127);
    }

    __libc_init_array();
    char **argv = runtime_copy_args(args);
    if (argv == nullptr) {
        _exit(127);
    }
    exit(main((int)args->args_num, argv));
}


_Noreturn void _exit(const int code) {
    if (state.api == nullptr) {
        __builtin_trap();
    }
    state.api->exit(code);
}


static char **runtime_copy_args(const struct task_start_args *args) {
    const uint64_t count = args->args_num;
    uint64_t strings_size = 0;
    for (uint64_t i = 0; i < count; i++) {
        if (args->args[i] == nullptr) {
            return nullptr;
        }
        const uint64_t size = strnlen(args->args[i], TASK_ARG_MAX_SIZE + 1);
        if (size > TASK_ARG_MAX_SIZE || strings_size > TASK_ARGS_MAX_TOTAL_SIZE - size - 1) {
            return nullptr;
        }
        strings_size += size + 1;
    }

    const uint64_t pointers_size = (count + 1) * sizeof(char*);
    if (pointers_size > UINT64_MAX - strings_size) {
        return nullptr;
    }
    char **copy = malloc(pointers_size + strings_size);
    if (copy == nullptr) {
        return nullptr;
    }

    char *data = (char*)(copy + count + 1);
    for (uint64_t i = 0; i < count; i++) {
        const uint64_t size = strlen(args->args[i]) + 1;
        memcpy(data, args->args[i], size);
        copy[i] = data;
        data += size;
    }
    copy[count] = nullptr;
    return copy;
}
