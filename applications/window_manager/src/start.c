//
// Created by nikita on 21.12.2026.
//

#include <kernel/kernel.h>
#include "main.h"

void _start(const struct task_start_args *args) {
    if (args->magick != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION) {
        return;
    }
    main(args->api, args->pid);
}
