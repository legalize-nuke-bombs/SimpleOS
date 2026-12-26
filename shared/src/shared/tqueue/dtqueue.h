#pragma once

#include "base.h"
#include "../limits.h"

#define DTQUEUE_DEFINE(NAME, TYPE, CAPACITY, ALLOCATE, FREE) \
    _Static_assert((CAPACITY) > 0, "Queue capacity must be positive"); \
    _Static_assert((CAPACITY) <= UINT64_MAX / sizeof(TYPE), "Queue storage size overflow"); \
    \
    typedef struct { \
        TYPE *data; \
        uint64_t capacity; \
        uint64_t begin; \
        uint64_t end; \
    } NAME; \
    \
    static inline bool NAME##_ensure_storage(NAME *queue) { \
        if (queue->data != NULL) { \
            return true; \
        } \
        queue->data = ALLOCATE(queue->capacity * sizeof(TYPE)); \
        return queue->data != NULL; \
    } \
    \
    TQUEUE_BASE_DEFINE(NAME, TYPE) \
    \
    static inline bool NAME##_create_with_capacity(NAME *queue, const uint64_t capacity) { \
        if (capacity == 0 || capacity > UINT64_MAX / sizeof(TYPE)) { \
            return false; \
        } \
        queue->data = NULL; \
        queue->capacity = capacity; \
        queue->begin = 0; \
        queue->end = 0; \
        return true; \
    } \
    \
    static inline void NAME##_create(NAME *queue) { \
        NAME##_create_with_capacity(queue, (CAPACITY)); \
    } \
    \
    static inline void NAME##_destroy(NAME *queue) { \
        if (queue->data != NULL) { \
            FREE(queue->data); \
        } \
        queue->data = NULL; \
        queue->capacity = 0; \
        queue->begin = 0; \
        queue->end = 0; \
    }
