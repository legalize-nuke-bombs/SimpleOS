#include <simple_runtime.h>
#include <stdlib.h>


struct state state;


int main(int argc, char *argv[]);
_Noreturn void _exit(int code);


void _start(const struct task_start_args *args)
{
    if (args == NULL || args->magic != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == NULL) {
        return;
    }

    state.api = args->api;

    const int argc = (int)args->args_num;
    char *argv[argc + 1];
    for (int i = 0; i < argc; i++) {
        argv[i] = (char *)args->args[i];
    }
    argv[argc] = NULL;

    exit(main(argc, argv));
}


_Noreturn void _exit(const int code) {
    state.api->exit(code);
}
