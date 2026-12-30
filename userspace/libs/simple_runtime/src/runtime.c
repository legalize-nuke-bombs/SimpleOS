#include <simple_runtime.h>
#include <stdlib.h>


struct state state;


int main(int argc, char *argv[]);
_Noreturn void _exit(int code);


void _start(const struct task_start_args *args)
{
    if (args == NULL || args->magic != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == NULL || args->args == NULL) {
        return;
    }

    state.api = args->api;
    state.pid = args->pid;
    state.stdout_pid = args->stdout_pid;
    state.stderr_pid = args->stderr_pid;
    exit(main((int)args->args_num, args->args));
}


_Noreturn void _exit(const int code) {
    state.api->exit(code);
}
