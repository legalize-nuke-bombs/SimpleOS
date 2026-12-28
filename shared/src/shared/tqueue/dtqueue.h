#pragma once

#include "base.h"
#include "../limits.h"

#define DTQUEUE_DEFINE(NAME, TYPE, CAPACITY, ALLOCATE, FREE) \
    _Static_assert((CAPACITY) > 0, "Queue capacity must be positive"); \
    _Static_assert((CAPACITY) <= UINT64_MAX / sizeof(TYPE), "Queue storage size overflow"); \
    \
    typedef struct NAME { \
        TYPE *data; \
        uint64_t capacity; \
        uint64_t head; \
        uint64_t count; \
    } NAME; \
    \
    static inline bool NAME##_reserve(NAME *queue) { \
        if (queue->data) { \
            return true; \
        } \
        if (queue->capacity == 0) { \
            return false; \
        } \
        queue->data = ALLOCATE(queue->capacity * sizeof(TYPE)); \
        return queue->data; \
    } \
    \
    TQUEUE_BASE_DEFINE(NAME, TYPE, queue->data, queue->capacity, NAME##_reserve(queue)) \
    \
    static inline bool NAME##_create_with_capacity(NAME *queue, const uint64_t capacity) { \
        *queue = (NAME){0}; \
        if (capacity == 0 || capacity > UINT64_MAX / sizeof(TYPE)) { \
            return false; \
        } \
        queue->capacity = capacity; \
        return true; \
    } \
    \
    static inline void NAME##_create(NAME *queue) { \
        NAME##_create_with_capacity(queue, (CAPACITY)); \
    } \
    \
    static inline void NAME##_destroy(NAME *queue) { \
        if (queue->data) { \
            FREE(queue->data); \
        } \
        *queue = (NAME){0}; \
    }
