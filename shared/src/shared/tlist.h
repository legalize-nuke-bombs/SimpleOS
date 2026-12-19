#ifndef SIMPLEOS_SHARED_TLIST_H
#define SIMPLEOS_SHARED_TLIST_H

#include "types.h"
#include "memory.h"
#include "limits.h"

#define TLIST_DEFAULT_CAPACITY 8

#define TLIST_DEFINE(NAME, TYPE, ALLOC_FN, FREE_FN) \
    typedef struct { \
        TYPE *data; \
        uint64_t capacity; \
        uint64_t count; \
    } NAME; \
    \
    static inline void NAME##_create(NAME *list) { \
        list->data = NULL; \
        list->capacity = 0; \
        list->count = 0; \
    } \
    \
    static inline void NAME##_destroy(NAME *list) { \
        if (list->data) { \
            FREE_FN(list->data); \
            list->data = NULL; \
        } \
        list->capacity = 0; \
        list->count = 0; \
    } \
    \
    static inline bool NAME##_reserve(NAME *list, uint64_t min_capacity) { \
        if (min_capacity <= list->capacity) { \
            return true; \
        } \
        const uint64_t max_elements = UINT64_MAX / sizeof(TYPE); \
        if (min_capacity > max_elements) { \
            return false; \
        } \
        uint64_t new_capacity = list->capacity > 0 ? list->capacity : TLIST_DEFAULT_CAPACITY; \
        while (new_capacity < min_capacity) { \
            if (new_capacity > max_elements / 2) { \
                new_capacity = max_elements; \
                break; \
            } \
            new_capacity *= 2; \
        } \
        if (new_capacity > max_elements) { \
            new_capacity = max_elements; \
        } \
        TYPE *new_ptr = (TYPE *)ALLOC_FN(sizeof(TYPE) * new_capacity); \
        if (!new_ptr) { \
            return false; \
        } \
        if (list->data) { \
            memcpy(new_ptr, list->data, sizeof(TYPE) * list->count); \
            FREE_FN(list->data); \
        } \
        list->data = new_ptr; \
        list->capacity = new_capacity; \
        return true; \
    } \
    \
    static inline bool NAME##_resize(NAME *list, uint64_t new_count) { \
        if (!NAME##_reserve(list, new_count)) { \
            return false; \
        } \
        if (new_count > list->count) { \
            memset(&list->data[list->count], 0, (new_count - list->count) * sizeof(TYPE)); \
        } \
        list->count = new_count; \
        return true; \
    } \
    \
    static inline bool NAME##_add(NAME *list, TYPE element) { \
        if (list->count == list->capacity) { \
            if (!NAME##_reserve(list, list->capacity + 1)) { \
                return false; \
            } \
        } \
        list->data[list->count++] = element; \
        return true; \
    } \
    \
    static inline bool NAME##_set(NAME *list, uint64_t index, TYPE element) { \
        if (index >= list->count) { \
            return false; \
        } \
        list->data[index] = element; \
        return true; \
    } \
    \
    static inline TYPE *NAME##_get(const NAME *list, uint64_t index) { \
        if (index >= list->count) { \
            return NULL; \
        } \
        return &list->data[index]; \
    } \
    \
    static inline TYPE *NAME##_front(const NAME *list) { \
        return list->count > 0 ? &list->data[0] : NULL; \
    } \
    \
    static inline TYPE *NAME##_back(const NAME *list) { \
        return list->count > 0 ? &list->data[list->count - 1] : NULL; \
    } \
    \
    static inline void NAME##_pop_back(NAME *list) { \
        if (list->count > 0) { \
            list->count--; \
        } \
    } \
    \
    static inline void NAME##_clear(NAME *list) { \
        list->count = 0; \
    } \
    \
    static inline uint64_t NAME##_count(const NAME *list) { \
        return list->count; \
    } \
    \
    static inline uint64_t NAME##_capacity(const NAME *list) { \
        return list->capacity; \
    } \
    \
    static inline bool NAME##_empty(const NAME *list) { \
        return list->count == 0; \
    }

#endif
