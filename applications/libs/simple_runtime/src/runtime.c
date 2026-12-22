#include "state.h"
#include "memory.h"
#include "file.h"


struct state state;


int main(int argc, char* args[]);


void _start(const struct task_start_args *args)
{
    if (args == NULL || args->magick != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == NULL) {
        return;
    }

    state.api = args->api;
    state.pid = args->pid;

    const int exit_code = main((int)args->args_num, (char**)args->args);

    files_close_all();
    memory_release_all();

    state.api->exit(state.pid, exit_code);
}
