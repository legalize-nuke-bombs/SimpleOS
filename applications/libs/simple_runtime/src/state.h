#ifndef SIMPLE_RUNTIME_STATE_H
#define SIMPLE_RUNTIME_STATE_H

#include <kernel.h>

struct state {
    const api *api;
};

extern struct state state;

#endif
