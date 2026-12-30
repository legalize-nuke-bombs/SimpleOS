#pragma once

#include <kernel.h>

struct state {
    const api *api;
    uint64_t pid;
    uint64_t display_tab;
};

extern struct state state;
