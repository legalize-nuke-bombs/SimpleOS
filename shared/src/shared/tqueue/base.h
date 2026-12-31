#pragma once

#include "../types.h"
#include "../memory.h"

#define TQUEUE_BASE_DEFINE(NAME, TYPE, DATA_EXPR, CAPACITY_EXPR, ENSURE_EXPR) \
    static inline uint64_t NAME##_count(const NAME *queue) { \
        return queue->count; \
    } \
    \
    static inline bool NAME##_empty(const NAME *queue) { \
        return queue->count == 0; \
    } \
    \
    static inline uint64_t NAME##_capacity(const NAME *queue) { \
        return CAPACITY_EXPR; \
    } \
    \
    static inline bool NAME##_full(const NAME *queue) { \
        return queue->count == CAPACITY_EXPR; \
    } \
    \
    static inline TYPE const* NAME##_get(const NAME *queue, const uint64_t index) { \
        if (index >= queue->count) { \
            return nullptr; \
        } \
        uint64_t position = queue->head + index; \
        if (position >= CAPACITY_EXPR) { \
            position -= CAPACITY_EXPR; \
        } \
        return &(DATA_EXPR)[position]; \
    } \
    \
    static inline TYPE const* NAME##_front(const NAME *queue) { \
        return NAME##_get(queue, 0); \
    } \
    \
    static inline TYPE const* NAME##_back(const NAME *queue) { \
        return NAME##_empty(queue) ? nullptr : NAME##_get(queue, queue->count - 1); \
    } \
    \
    static inline bool NAME##_push(NAME *queue, TYPE const *element) { \
        if (element == nullptr || NAME##_full(queue) || !(ENSURE_EXPR)) { \
            return false; \
        } \
        uint64_t tail = queue->head + queue->count; \
        if (tail >= CAPACITY_EXPR) { \
            tail -= CAPACITY_EXPR; \
        } \
        (DATA_EXPR)[tail] = *element; \
        queue->count++; \
        return true; \
    } \
    \
    static inline void NAME##_pop_front(NAME *queue) { \
        if (queue->count == 0) { \
            return; \
        } \
        queue->head++; \
        if (queue->head >= CAPACITY_EXPR) { \
            queue->head = 0; \
        } \
        queue->count--; \
        if (queue->count == 0) { \
            queue->head = 0; \
        } \
    } \
    \
    static inline uint64_t NAME##_discard_front(NAME *queue, const uint64_t size) { \
        const uint64_t result = size < queue->count ? size : queue->count; \
        if (result == 0) { \
            return 0; \
        } \
        queue->head += result; \
        if (queue->head >= CAPACITY_EXPR) { \
            queue->head -= CAPACITY_EXPR; \
        } \
        queue->count -= result; \
        if (queue->count == 0) { \
            queue->head = 0; \
        } \
        return result; \
    } \
    \
    static inline void NAME##_pop_back(NAME *queue) { \
        if (queue->count > 0) { \
            queue->count--; \
        } \
        if (queue->count == 0) { \
            queue->head = 0; \
        } \
    } \
    \
    static inline bool NAME##_resize(NAME *queue, const uint64_t new_count) { \
        if (new_count > CAPACITY_EXPR) { \
            return false; \
        } \
        if (new_count <= queue->count) { \
            queue->count = new_count; \
            if (queue->count == 0) { \
                queue->head = 0; \
            } \
            return true; \
        } \
        if (!(ENSURE_EXPR)) { \
            return false; \
        } \
        const uint64_t added = new_count - queue->count; \
        uint64_t tail = queue->head + queue->count; \
        if (tail >= CAPACITY_EXPR) { \
            tail -= CAPACITY_EXPR; \
        } \
        const uint64_t first = added < CAPACITY_EXPR - tail ? added : CAPACITY_EXPR - tail; \
        memset(&(DATA_EXPR)[tail], 0, first * sizeof(TYPE)); \
        if (first < added) { \
            memset(DATA_EXPR, 0, (added - first) * sizeof(TYPE)); \
        } \
        queue->count = new_count; \
        return true; \
    } \
    \
    static inline void NAME##_clear(NAME *queue) { \
        queue->head = 0; \
        queue->count = 0; \
    } \
    \
    static inline uint64_t NAME##_read(NAME *queue, const uint64_t size, TYPE *output) { \
        if (output == nullptr && size) { \
            return 0; \
        } \
        const uint64_t result = size < queue->count ? size : queue->count; \
        if (result == 0) { \
            return 0; \
        } \
        const uint64_t first = result < CAPACITY_EXPR - queue->head ? result : CAPACITY_EXPR - queue->head; \
        memcpy(output, &(DATA_EXPR)[queue->head], first * sizeof(TYPE)); \
        if (first < result) { \
            memcpy(output + first, DATA_EXPR, (result - first) * sizeof(TYPE)); \
        } \
        queue->head += result; \
        if (queue->head >= CAPACITY_EXPR) { \
            queue->head -= CAPACITY_EXPR; \
        } \
        queue->count -= result; \
        if (queue->count == 0) { \
            queue->head = 0; \
        } \
        return result; \
    } \
    \
    static inline uint64_t NAME##_write(NAME *queue, const uint64_t size, TYPE const *input) { \
        if (size == 0 || input == nullptr || NAME##_full(queue) || !(ENSURE_EXPR)) { \
            return 0; \
        } \
        const uint64_t available = CAPACITY_EXPR - queue->count; \
        const uint64_t result = size < available ? size : available; \
        uint64_t tail = queue->head + queue->count; \
        if (tail >= CAPACITY_EXPR) { \
            tail -= CAPACITY_EXPR; \
        } \
        const uint64_t first = result < CAPACITY_EXPR - tail ? result : CAPACITY_EXPR - tail; \
        memcpy(&(DATA_EXPR)[tail], input, first * sizeof(TYPE)); \
        if (first < result) { \
            memcpy(DATA_EXPR, input + first, (result - first) * sizeof(TYPE)); \
        } \
        queue->count += result; \
        return result; \
    }
