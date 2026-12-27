#pragma once

#include "../types.h"

#define TQUEUE_BASE_DEFINE(NAME, TYPE) \
    static inline uint64_t NAME##_count(const NAME *queue) { \
        return queue->end - queue->begin; \
    } \
    \
    static inline bool NAME##_empty(const NAME *queue) { \
        return NAME##_count(queue) == 0; \
    } \
    \
    static inline uint64_t NAME##_capacity(const NAME *queue) { \
        return queue->capacity; \
    } \
    \
    static inline bool NAME##_full(const NAME *queue) { \
        return NAME##_count(queue) == queue->capacity; \
    } \
    \
    static inline uint64_t NAME##_begin(const NAME *queue) { \
        return queue->begin; \
    } \
    \
    static inline uint64_t NAME##_end(const NAME *queue) { \
        return queue->end; \
    } \
    \
    static inline TYPE* NAME##_get(const NAME *queue, const uint64_t position) { \
        if (position < queue->begin || position >= queue->end) { \
            return NULL; \
        } \
        return (TYPE*)&queue->data[position % queue->capacity]; \
    } \
    \
    static inline TYPE* NAME##_front(const NAME *queue) { \
        return NAME##_get(queue, queue->begin); \
    } \
    \
    static inline TYPE* NAME##_back(const NAME *queue) { \
        return NAME##_empty(queue) ? NULL : NAME##_get(queue, queue->end - 1); \
    } \
    \
    static inline bool NAME##_push(NAME *queue, TYPE const *element) { \
        if (element == NULL || NAME##_full(queue) || !NAME##_ensure_storage(queue)) { \
            return false; \
        } \
        queue->data[queue->end % queue->capacity] = *element; \
        queue->end++; \
        return true; \
    } \
    \
    static inline void NAME##_pop_front(NAME *queue) { \
        if (!NAME##_empty(queue)) { \
            queue->begin++; \
        } \
    } \
    \
    static inline uint64_t NAME##_discard_front(NAME *queue, const uint64_t size) { \
        const uint64_t count = NAME##_count(queue); \
        const uint64_t result = size < count ? size : count; \
        queue->begin += result; \
        return result; \
    } \
    \
    static inline void NAME##_pop_back(NAME *queue) { \
        if (!NAME##_empty(queue)) { \
            queue->end--; \
        } \
    } \
    \
    static inline bool NAME##_resize(NAME *queue, const uint64_t new_count) { \
        if (new_count > queue->capacity) { \
            return false; \
        } \
        if (new_count <= NAME##_count(queue)) { \
            queue->end = queue->begin + new_count; \
            return true; \
        } \
        if (!NAME##_ensure_storage(queue)) { \
            return false; \
        } \
        while (NAME##_count(queue) < new_count) { \
            queue->data[queue->end % queue->capacity] = (TYPE){0}; \
            queue->end++; \
        } \
        return true; \
    } \
    \
    static inline void NAME##_clear(NAME *queue) { \
        queue->begin = 0; \
        queue->end = 0; \
    } \
    \
    static inline uint64_t NAME##_read(NAME *queue, const uint64_t size, TYPE *output) { \
        if (output == NULL && size != 0) { \
            return 0; \
        } \
        uint64_t result = 0; \
        while (result < size) { \
            TYPE *element = NAME##_front(queue); \
            if (element == NULL) { \
                break; \
            } \
            output[result++] = *element; \
            NAME##_pop_front(queue); \
        } \
        return result; \
    } \
    \
    static inline uint64_t NAME##_write(NAME *queue, const uint64_t size, const TYPE *input) { \
        if (size == 0 || input == NULL || NAME##_full(queue) || !NAME##_ensure_storage(queue)) { \
            return 0; \
        } \
        const uint64_t available = queue->capacity - NAME##_count(queue); \
        const uint64_t result = size < available ? size : available; \
        for (uint64_t i = 0; i < result; i++) { \
            queue->data[queue->end % queue->capacity] = input[i]; \
            queue->end++; \
        } \
        return result; \
    }
