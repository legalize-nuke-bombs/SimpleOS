//
// Created by nikita on 19.12.2026.
//

#pragma once

#include "types.h"
#include "memory.h"

#define TDICT_DEFAULT_BUCKET_SHIFT 4U
#define TDICT_MAX_BUCKET_SHIFT 30U
#define TDICT_NONE (-1)

#define TDICT_DEFINE(NAME, KEY_T, VAL_T, HASH_FN, EQUALS_FN, ALLOC_FN, FREE_FN) \
\
typedef struct NAME##_stored_value { \
    KEY_T key; \
    VAL_T value; \
    uint64_t hash; \
    int32_t next_free_value_index; \
    bool occupied; \
} NAME##_stored_value; \
\
typedef struct NAME { \
    NAME##_stored_value *values; \
    int32_t *buckets; \
    uint64_t values_capacity; \
    uint64_t values_used; \
    uint64_t count; \
    int32_t free_value_index; \
    uint32_t bucket_shift; \
} NAME; \
\
typedef struct NAME##_iterator { \
    uint64_t value_index; \
} NAME##_iterator; \
\
static inline uint64_t NAME##_internal_bucket_count(const NAME *this); \
static inline uint64_t NAME##_internal_bucket_mask(const NAME *this); \
static inline void NAME##_internal_reset_buckets(NAME *this); \
static inline int32_t NAME##_internal_find_bucket(const NAME *this, KEY_T const *key, uint64_t hash); \
static inline void NAME##_internal_place_value(NAME *this, int32_t value_index); \
static inline bool NAME##_internal_allocate_values(NAME *this, uint32_t bucket_shift); \
static inline int32_t NAME##_internal_take_value(NAME *this); \
\
static inline void NAME##_create(NAME *this) { \
    this->values = nullptr; \
    this->buckets = nullptr; \
    this->values_capacity = 0; \
    this->values_used = 0; \
    this->count = 0; \
    this->free_value_index = TDICT_NONE; \
    this->bucket_shift = TDICT_DEFAULT_BUCKET_SHIFT; \
} \
\
static inline void NAME##_destroy(NAME *this) { \
    if (this->values) { \
        FREE_FN(this->values); \
    } \
    this->values = nullptr; \
    this->buckets = nullptr; \
    this->values_capacity = 0; \
    this->values_used = 0; \
    this->count = 0; \
    this->free_value_index = TDICT_NONE; \
    this->bucket_shift = TDICT_DEFAULT_BUCKET_SHIFT; \
} \
\
static inline uint64_t NAME##_count(const NAME *this) { \
    return this->count; \
} \
\
static inline bool NAME##_try_add(NAME *this, KEY_T const *key, VAL_T const value) { \
    KEY_T const key_copy = *key; \
    const uint64_t hash = HASH_FN(&key_copy); \
    if (NAME##_internal_find_bucket(this, &key_copy, hash) != TDICT_NONE) { \
        return false; \
    } \
    const int32_t value_index = NAME##_internal_take_value(this); \
    if (value_index == TDICT_NONE) { \
        return false; \
    } \
    NAME##_stored_value *stored_value = &this->values[value_index]; \
    stored_value->key = key_copy; \
    stored_value->value = value; \
    stored_value->hash = hash; \
    stored_value->next_free_value_index = TDICT_NONE; \
    stored_value->occupied = true; \
    NAME##_internal_place_value(this, value_index); \
    this->count++; \
    return true; \
} \
\
static inline VAL_T* NAME##_get_ptr(const NAME *this, KEY_T const *key) { \
    const int32_t bucket = NAME##_internal_find_bucket(this, key, HASH_FN(key)); \
    return bucket == TDICT_NONE ? nullptr : &this->values[this->buckets[bucket]].value; \
} \
\
static inline bool NAME##_remove(NAME *this, KEY_T const *key) { \
    const int32_t bucket = NAME##_internal_find_bucket(this, key, HASH_FN(key)); \
    if (bucket == TDICT_NONE) { \
        return false; \
    } \
    const int32_t value_index = this->buckets[bucket]; \
    NAME##_stored_value *stored_value = &this->values[value_index]; \
    stored_value->occupied = false; \
    stored_value->next_free_value_index = this->free_value_index; \
    this->free_value_index = value_index; \
    const uint64_t mask = NAME##_internal_bucket_mask(this); \
    uint64_t hole = (uint64_t)bucket; \
    this->buckets[hole] = TDICT_NONE; \
    for (uint64_t i = (hole + 1) & mask; this->buckets[i] != TDICT_NONE; i = (i + 1) & mask) { \
        const uint64_t home = this->values[this->buckets[i]].hash & mask; \
        if (((i - home) & mask) >= ((i - hole) & mask)) { \
            this->buckets[hole] = this->buckets[i]; \
            this->buckets[i] = TDICT_NONE; \
            hole = i; \
        } \
    } \
    this->count--; \
    if (this->count == 0) { \
        this->values_used = 0; \
        this->free_value_index = TDICT_NONE; \
    } \
    return true; \
} \
\
static inline NAME##_iterator NAME##_begin(const NAME *this) { \
    (void)this; \
    return (NAME##_iterator){ .value_index = 0 }; \
} \
\
static inline bool NAME##_next(const NAME *this, NAME##_iterator *iterator, KEY_T const **key, VAL_T **value) { \
    while (iterator->value_index < this->values_used) { \
        NAME##_stored_value *stored_value = &this->values[iterator->value_index++]; \
        if (stored_value->occupied) { \
            if (key != nullptr) { \
                *key = &stored_value->key; \
            } \
            if (value != nullptr) { \
                *value = &stored_value->value; \
            } \
            return true; \
        } \
    } \
    return false; \
} \
\
static inline uint64_t NAME##_internal_bucket_count(const NAME *this) { \
    return 1ULL << this->bucket_shift; \
} \
static inline uint64_t NAME##_internal_bucket_mask(const NAME *this) { \
    return NAME##_internal_bucket_count(this) - 1ULL; \
} \
static inline void NAME##_internal_reset_buckets(NAME *this) { \
    memset32(this->buckets, (uint32_t)TDICT_NONE, NAME##_internal_bucket_count(this)); \
} \
static inline int32_t NAME##_internal_find_bucket(const NAME *this, KEY_T const *key, const uint64_t hash) { \
    if (this->buckets == nullptr) { \
        return TDICT_NONE; \
    } \
    const uint64_t mask = NAME##_internal_bucket_mask(this); \
    for (uint64_t i = hash & mask; this->buckets[i] != TDICT_NONE; i = (i + 1) & mask) { \
        const NAME##_stored_value *stored_value = &this->values[this->buckets[i]]; \
        if (stored_value->hash == hash && EQUALS_FN(&stored_value->key, key)) { \
            return (int32_t)i; \
        } \
    } \
    return TDICT_NONE; \
} \
static inline void NAME##_internal_place_value(NAME *this, const int32_t value_index) { \
    const uint64_t mask = NAME##_internal_bucket_mask(this); \
    uint64_t bucket = this->values[value_index].hash & mask; \
    while (this->buckets[bucket] != TDICT_NONE) { \
        bucket = (bucket + 1) & mask; \
    } \
    this->buckets[bucket] = value_index; \
} \
static inline bool NAME##_internal_allocate_values(NAME *this, const uint32_t bucket_shift) { \
    const uint64_t bucket_count = 1ULL << bucket_shift; \
    const uint64_t values_capacity = bucket_count / 2ULL; \
    NAME##_stored_value *values = ALLOC_FN( \
        sizeof(NAME##_stored_value) * values_capacity + sizeof(int32_t) * bucket_count \
    ); \
    if (values == nullptr) { \
        return false; \
    } \
    if (this->values_used > 0) { \
        memcpy(values, this->values, sizeof(NAME##_stored_value) * this->values_used); \
    } \
    if (this->values) { \
        FREE_FN(this->values); \
    } \
    this->values = values; \
    this->buckets = (int32_t*)(values + values_capacity); \
    this->values_capacity = values_capacity; \
    this->bucket_shift = bucket_shift; \
    NAME##_internal_reset_buckets(this); \
    for (uint64_t i = 0; i < this->values_used; i++) { \
        if (this->values[i].occupied) { \
            NAME##_internal_place_value(this, (int32_t)i); \
        } \
    } \
    return true; \
} \
static inline int32_t NAME##_internal_take_value(NAME *this) { \
    if (this->free_value_index != TDICT_NONE) { \
        const int32_t value_index = this->free_value_index; \
        this->free_value_index = this->values[value_index].next_free_value_index; \
        return value_index; \
    } \
    if (this->values == nullptr) { \
        if (!NAME##_internal_allocate_values(this, this->bucket_shift)) { \
            return TDICT_NONE; \
        } \
    } \
    else if (this->values_used == this->values_capacity) { \
        if (this->bucket_shift >= TDICT_MAX_BUCKET_SHIFT) { \
            return TDICT_NONE; \
        } \
        if (!NAME##_internal_allocate_values(this, this->bucket_shift + 1)) { \
            return TDICT_NONE; \
        } \
    } \
    return (int32_t)(this->values_used++); \
}
