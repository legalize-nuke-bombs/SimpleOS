//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_TLIST_H
#define SIMPLEOS_TLIST_H

#include "types.h"
#include "memory.h"
#include "limits.h"


#define TLIST_DEFAULT_CAPACITY 4



#define TLIST_DEFINE(NAME, TYPE) \
    typedef struct { \
        TYPE *data; \
        uint64_t capacity; \
        uint64_t count; \
    } NAME; \
    static inline bool NAME##_grow_to(NAME *this, uint64_t min_capacity) { \
        if (min_capacity <= this->capacity) { \
            return true; \
        } \
        const uint64_t max_elements = UINT64_MAX / sizeof(TYPE); \
        if (min_capacity > max_elements) { \
            return false; \
        } \
        uint64_t new_capacity = this->capacity > 0 ? this->capacity : TLIST_DEFAULT_CAPACITY; \
        if (new_capacity > max_elements) { \
            new_capacity = max_elements; \
        } \
        while (new_capacity < min_capacity) { \
            if (new_capacity > max_elements / 2) { \
                new_capacity = min_capacity; \
                break; \
            } \
            new_capacity *= 2; \
        } \
        TYPE *new_ptr = malloc(sizeof(TYPE) * new_capacity); \
        if (new_ptr == NULL) { \
            return false; \
        } \
        if (this->data) { \
            memcpy(new_ptr, this->data, sizeof(TYPE) * this->count); \
            free(this->data); \
        } \
        this->data = new_ptr; \
        this->capacity = new_capacity; \
        return true; \
    } \
    static inline bool NAME##_grow(NAME *this) { \
        const uint64_t max_elements = UINT64_MAX / sizeof(TYPE); \
        if (this->capacity >= max_elements) { \
            return false; \
        } \
        const uint64_t new_capacity = this->capacity > 0 \
            ? (this->capacity > max_elements / 2 ? max_elements : this->capacity * 2) \
            : TLIST_DEFAULT_CAPACITY; \
        return NAME##_grow_to(this, new_capacity); \
    } \
    static inline bool NAME##_resize(NAME *this, uint64_t new_count) { \
        if (!NAME##_grow_to(this, new_count)) { \
            return false; \
        } \
        if (new_count > this->count) { \
            memset(&this->data[this->count], 0, (new_count - this->count) * sizeof(TYPE)); \
        } \
        this->count = new_count; \
        return true; \
    } \
    static inline NAME NAME##_create(void) { \
        NAME this = { 0 }; \
        NAME##_grow(&this); \
        return this; \
    } \
    static inline void NAME##_destroy(NAME *this) { \
        if (this->data) { \
            free(this->data); \
            this->data = NULL; \
        } \
        this->capacity = 0; \
        this->count = 0; \
    } \
    static inline bool NAME##_add(NAME *this, TYPE element) { \
        if (this->count >= this->capacity) { \
            if (!NAME##_grow(this)) { \
                return false; \
            } \
        } \
        this->data[this->count++] = element; \
        return true; \
    } \
    static inline bool NAME##_set_n(NAME *this, uint64_t index, const TYPE *elements, uint64_t n) { \
        if (n == 0) { \
            return index <= this->count; \
        } \
        if (index >= this->count || n > this->count - index) { \
            return false; \
        } \
        memcpy(&this->data[index], elements, n * sizeof(TYPE)); \
        return true; \
    } \
    static inline bool NAME##_set_front(NAME *this, TYPE element) { \
        if (this->count == 0) { \
            return false; \
        } \
        this->data[0] = element; \
        return true; \
    } \
    static inline bool NAME##_set_back(NAME *this, TYPE element) { \
        if (this->count == 0) { \
            return false; \
        } \
        this->data[this->count - 1] = element; \
        return true; \
    } \
    static inline const TYPE *NAME##_get(const NAME *this, uint64_t index) { \
        if (index >= this->count) { \
            return NULL; \
        } \
        return &this->data[index]; \
    } \
    static inline bool NAME##_get_n(const NAME *this, uint64_t index, TYPE *out_elements, uint64_t n) { \
        if (n == 0) { \
            return index <= this->count; \
        } \
        if (index >= this->count || n > this->count - index) { \
            return false; \
        } \
        memcpy(out_elements, &this->data[index], n * sizeof(TYPE)); \
        return true; \
    } \
    static inline TYPE *NAME##_front(NAME *this) { \
        if (this->count == 0) { \
            return NULL; \
        } \
        return &this->data[0]; \
    } \
    static inline TYPE *NAME##_back(NAME *this) { \
        if (this->count == 0) { \
            return NULL; \
        } \
        return &this->data[this->count - 1]; \
    } \
    static inline uint64_t NAME##_capacity(const NAME *this) { \
        return this->capacity; \
    } \
    static inline uint64_t NAME##_count(const NAME *this) { \
        return this->count; \
    } \
    static inline bool NAME##_empty(const NAME *this) { \
        return this->count == 0; \
    } \
    static inline void NAME##_clear(NAME *this) { \
        this->count = 0; \
    } \
    static inline void NAME##_pop_back(NAME *this) { \
        if (this->count == 0) { \
            return; \
        } \
        this->count--; \
    }

#endif //SIMPLEOS_TLIST_H
