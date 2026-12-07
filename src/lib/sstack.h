#ifndef SSTACK_H
#define SSTACK_H

#include "types.h"

#define SSTACK_DEFINE(NAME, TYPE, CAP) \
    typedef struct { \
        TYPE data[(CAP)]; \
        uint64_t top; \
    } NAME; \
    static inline NAME NAME##_create(void) { \
        return (NAME){ .top = 0 }; \
    } \
    static inline void NAME##_destroy(NAME *this) { \
        (void)this; \
    } \
    static inline bool NAME##_empty(const NAME *this) { \
        return this->top == 0; \
    } \
    static inline uint64_t NAME##_count(const NAME *this) { \
        return this->top; \
    } \
    static inline bool NAME##_push(NAME *this, TYPE val) { \
        if (this->top >= (CAP)) return false; \
        this->data[this->top++] = val; \
        return true; \
    } \
    static inline bool NAME##_pop(NAME *this, TYPE *out) { \
        if (this->top == 0) return false; \
        if (out) *out = this->data[--this->top]; \
        else --this->top; \
        return true; \
    } \
    static inline bool NAME##_push_n(NAME *self, const TYPE *src, uint64_t n) { \
        if (self->top + n > (CAP)) return false; \
        __builtin_memcpy(&self->data[self->top], src, n * sizeof(TYPE)); \
        self->top += n; \
        return true; \
    } \
    static inline bool NAME##_pop_n(NAME *self, TYPE *dst, uint64_t n) { \
        if (self->top < n) return false; \
        self->top -= n; \
        if (dst) __builtin_memcpy(dst, &self->data[self->top], n * sizeof(TYPE)); \
        return true; \
    } \
    static inline TYPE *NAME##_back(NAME *this) { \
        if (this->top == 0) return 0; \
        return &this->data[this->top - 1]; \
    }

#endif
