//
// Created by nikita on 16.12.2026.
//

#include "main.h"

void _start(const struct task_start_args *args) {
    main(args->api, args->pid);
}
