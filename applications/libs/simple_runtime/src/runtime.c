#include "state.h"


struct state state;


int main(int argc, char* args[]);


void _start(const struct task_start_args *args)
{
    if (args == NULL || args->magick != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == NULL) {
        return;
    }

    state.api = args->api;

    const int exit_code = main((int)args->args_num, (char**)args->args);
    state.api->exit(exit_code);
}
