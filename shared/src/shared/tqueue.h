#ifndef SIMPLEOS_SHARED_TQUEUE_H
#define SIMPLEOS_SHARED_TQUEUE_H

#include "types.h"

#define TQUEUE_DEFINE(NAME, TYPE, CAPACITY) \
    _Static_assert((CAPACITY) > 0, "Queue capacity must be positive"); \
    \
    typedef struct { \
        TYPE data[CAPACITY]; \
        uint64_t begin; \
        uint64_t end; \
    } NAME; \
    \
    static inline void NAME##_create(NAME *queue) { \
        queue->begin = 0; \
        queue->end = 0; \
    } \
    \
    static inline uint64_t NAME##_count(const NAME *queue) { \
        return queue->end - queue->begin; \
    } \
    \
    static inline bool NAME##_empty(const NAME *queue) { \
        return NAME##_count(queue) == 0; \
    } \
    \
    static inline bool NAME##_full(const NAME *queue) { \
        return NAME##_count(queue) == (CAPACITY); \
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
        return (TYPE*)&queue->data[position % (CAPACITY)]; \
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
        if (element == NULL || NAME##_full(queue)) { \
            return false; \
        } \
        queue->data[queue->end % (CAPACITY)] = *element; \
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
    static inline void NAME##_pop_back(NAME *queue) { \
        if (!NAME##_empty(queue)) { \
            queue->end--; \
        } \
    } \
    \
    static inline bool NAME##_resize(NAME *queue, const uint64_t new_count) { \
        if (new_count > (CAPACITY)) { \
            return false; \
        } \
        if (new_count <= NAME##_count(queue)) { \
            queue->end = queue->begin + new_count; \
            return true; \
        } \
        while (NAME##_count(queue) < new_count) { \
            queue->data[queue->end % (CAPACITY)] = (TYPE){0}; \
            queue->end++; \
        } \
        return true; \
    } \
    \
    static inline void NAME##_clear(NAME *queue) { \
        queue->begin = 0; \
        queue->end = 0; \
    }

#endif
