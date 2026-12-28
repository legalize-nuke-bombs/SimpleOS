#pragma once

#include "base.h"

#define STQUEUE_DEFINE(NAME, TYPE, CAPACITY) \
    _Static_assert((CAPACITY) > 0, "Queue capacity must be positive"); \
    \
    typedef struct NAME { \
        TYPE storage[CAPACITY]; \
        uint64_t head; \
        uint64_t count; \
    } NAME; \
    \
    TQUEUE_BASE_DEFINE(NAME, TYPE, queue->storage, (CAPACITY), true) \
    \
    static inline void NAME##_create(NAME *queue) { \
        queue->head = 0; \
        queue->count = 0; \
    } \
    \
    static inline void NAME##_destroy(NAME *queue) { \
        queue->head = 0; \
        queue->count = 0; \
    }
