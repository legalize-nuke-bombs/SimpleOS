#pragma once

#include "base.h"

#define STQUEUE_DEFINE(NAME, TYPE, CAPACITY) \
    _Static_assert((CAPACITY) > 0, "Queue capacity must be positive"); \
    \
    typedef struct { \
        TYPE storage[CAPACITY]; \
        TYPE *data; \
        uint64_t capacity; \
        uint64_t begin; \
        uint64_t end; \
    } NAME; \
    \
    static inline bool NAME##_ensure_storage(NAME *queue) { \
        return true; \
    } \
    \
    TQUEUE_BASE_DEFINE(NAME, TYPE) \
    \
    static inline void NAME##_create(NAME *queue) { \
        queue->data = queue->storage; \
        queue->capacity = (CAPACITY); \
        queue->begin = 0; \
        queue->end = 0; \
    } \
    \
    static inline void NAME##_destroy(NAME *queue) { \
        queue->data = NULL; \
        queue->capacity = 0; \
        queue->begin = 0; \
        queue->end = 0; \
    }
