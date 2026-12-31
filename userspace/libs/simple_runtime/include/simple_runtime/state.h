#pragma once

#include <kernel.h>

struct state {
    const api *api;
    uint64_t pid;
};

extern struct state state;
