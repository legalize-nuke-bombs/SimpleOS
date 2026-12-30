#pragma once

#include <kernel.h>

struct state {
    const api *api;
    uint64_t pid;
    uint64_t stdout_pid;
    uint64_t stderr_pid;
};

extern struct state state;
