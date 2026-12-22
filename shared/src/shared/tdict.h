//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_SHARED_TDICT_H
#define SIMPLEOS_SHARED_TDICT_H

#include "types.h"
#include "memory.h"

#define TDICT_DEFAULT_DIM 4U
#define TDICT_MAX_DIM 30U
#define TDICT_NONE (-1)

#define DEFINE_TDICT(NAME, KEY_T, VAL_T, HASH_FN, EQUALS_FN, MALLOC_FN, FREE_FN) \
\
typedef struct NAME NAME; \
typedef struct NAME##_entry NAME##_entry; \
typedef struct NAME##_iterator NAME##_iterator; \
typedef struct NAME##_node NAME##_node; \
\
struct NAME##_entry { \
    KEY_T key; \
    VAL_T value; \
    uint64_t hash; \
    int32_t next_free; \
    bool occupied; \
}; \
\
struct NAME { \
    NAME##_entry *entries; \
    int32_t *index; \
    uint64_t entries_capacity; \
    uint64_t used; \
    uint64_t count; \
    int32_t free_head; \
    uint32_t dim; \
}; \
\
struct NAME##_iterator { \
    uint64_t position; \
}; \
\
struct NAME##_node { \
    const KEY_T *key; \
    VAL_T value; \
}; \
\
static inline uint64_t NAME##_index_capacity(const NAME *this) { \
    return 1ULL << this->dim; \
} \
static inline uint64_t NAME##_mask(const NAME *this) { \
    return NAME##_index_capacity(this) - 1ULL; \
} \
static inline void NAME##_index_reset(NAME *this) { \
    memset32(this->index, (uint32_t)TDICT_NONE, NAME##_index_capacity(this)); \
} \
\
static inline void NAME##_create_with_dim(NAME *this, uint32_t dim) { \
    if (dim == 0 || dim > TDICT_MAX_DIM) dim = TDICT_DEFAULT_DIM; \
    this->entries = NULL; \
    this->index = NULL; \
    this->entries_capacity = 0; \
    this->used = 0; \
    this->count = 0; \
    this->free_head = TDICT_NONE; \
    this->dim = dim; \
} \
\
static inline void NAME##_create(NAME *this) { \
    NAME##_create_with_dim(this, TDICT_DEFAULT_DIM); \
} \
\
static inline void NAME##_destroy(NAME *this) { \
    if (this->entries) { \
        FREE_FN(this->entries); \
        this->entries = NULL; \
        this->index = NULL; \
    } \
    this->entries_capacity = 0; \
    this->used = 0; \
    this->count = 0; \
    this->free_head = TDICT_NONE; \
} \
\
static inline uint64_t NAME##_count(const NAME *this) { \
    return this->count; \
} \
\
static inline int32_t NAME##_find_slot(const NAME *this, const KEY_T *key, uint64_t hash) { \
    if (this->index == NULL) return TDICT_NONE; \
    const uint64_t mask = NAME##_mask(this); \
    for (uint64_t i = hash & mask; this->index[i] != TDICT_NONE; i = (i + 1) & mask) { \
        const NAME##_entry *e = &this->entries[this->index[i]]; \
        if (e->hash == hash && EQUALS_FN(&e->key, key)) { \
            return (int32_t)i; \
        } \
    } \
    return TDICT_NONE; \
} \
\
static inline void NAME##_index_place(NAME *this, int32_t position) { \
    const uint64_t mask = NAME##_mask(this); \
    uint64_t i = this->entries[position].hash & mask; \
    while (this->index[i] != TDICT_NONE) { \
        i = (i + 1) & mask; \
    } \
    this->index[i] = position; \
} \
\
static inline bool NAME##_allocate_block(NAME *this, uint32_t dim) { \
    const uint64_t entries_capacity = (1ULL << dim) / 2ULL; \
    NAME##_entry *entries = MALLOC_FN( \
        sizeof(NAME##_entry) * entries_capacity + sizeof(int32_t) * (1ULL << dim) \
    ); \
    if (!entries) return false; \
    if (this->used > 0) { \
        memcpy(entries, this->entries, sizeof(NAME##_entry) * this->used); \
    } \
    if (this->entries) FREE_FN(this->entries); \
    this->entries = entries; \
    this->index = (int32_t *)(entries + entries_capacity); \
    this->entries_capacity = entries_capacity; \
    this->dim = dim; \
    NAME##_index_reset(this); \
    for (uint64_t pos = 0; pos < this->used; pos++) { \
        if (this->entries[pos].occupied) { \
            NAME##_index_place(this, (int32_t)pos); \
        } \
    } \
    return true; \
} \
\
static inline int32_t NAME##_take_position(NAME *this) { \
    if (this->free_head != TDICT_NONE) { \
        const int32_t pos = this->free_head; \
        this->free_head = this->entries[pos].next_free; \
        return pos; \
    } \
    if (this->entries == NULL) { \
        if (!NAME##_allocate_block(this, this->dim)) return TDICT_NONE; \
    } else if (this->used == this->entries_capacity) { \
        if (this->dim >= TDICT_MAX_DIM) return TDICT_NONE; \
        if (!NAME##_allocate_block(this, this->dim + 1)) return TDICT_NONE; \
    } \
    return (int32_t)(this->used++); \
} \
\
static inline bool NAME##_try_add(NAME *this, const KEY_T *key, VAL_T value) { \
    const uint64_t hash = HASH_FN(key); \
    if (NAME##_find_slot(this, key, hash) != TDICT_NONE) return false; \
    const int32_t pos = NAME##_take_position(this); \
    if (pos == TDICT_NONE) return false; \
    NAME##_entry *e = &this->entries[pos]; \
    e->key = *key; \
    e->value = value; \
    e->hash = hash; \
    e->next_free = TDICT_NONE; \
    e->occupied = true; \
    NAME##_index_place(this, pos); \
    this->count++; \
    return true; \
} \
\
static inline int32_t NAME##_find_position(const NAME *this, const KEY_T *key) { \
    const int32_t slot = NAME##_find_slot(this, key, HASH_FN(key)); \
    return slot == TDICT_NONE ? TDICT_NONE : (int32_t)this->index[slot]; \
} \
\
static inline VAL_T* NAME##_get_ptr(const NAME *this, const KEY_T *key) { \
    const int32_t position = NAME##_find_position(this, key); \
    return position == TDICT_NONE ? NULL : &this->entries[position].value; \
} \
\
static inline bool NAME##_remove(NAME *this, const KEY_T *key) { \
    int32_t hole = NAME##_find_slot(this, key, HASH_FN(key)); \
    if (hole == TDICT_NONE) return false; \
    const int32_t pos = this->index[hole]; \
    NAME##_entry *e = &this->entries[pos]; \
    e->occupied = false; \
    e->next_free = this->free_head; \
    this->free_head = pos; \
    const uint64_t mask = NAME##_mask(this); \
    uint64_t h = (uint64_t)hole; \
    this->index[h] = TDICT_NONE; \
    for (uint64_t i = (h + 1) & mask; this->index[i] != TDICT_NONE; i = (i + 1) & mask) { \
        const uint64_t home = this->entries[this->index[i]].hash & mask; \
        if (((i - home) & mask) >= ((i - h) & mask)) { \
            this->index[h] = this->index[i]; \
            this->index[i] = TDICT_NONE; \
            h = i; \
        } \
    } \
    this->count--; \
    if (this->count == 0) { \
        this->used = 0; \
        this->free_head = TDICT_NONE; \
    } \
    return true; \
} \
\
static inline void NAME##_clear(NAME *this) { \
    if (this->index != NULL) { \
        NAME##_index_reset(this); \
    } \
    this->used = 0; \
    this->count = 0; \
    this->free_head = TDICT_NONE; \
} \
\
static inline bool NAME##_shrink_to_fit(NAME *this) { \
    if (this->entries == NULL) return false; \
    if (this->count == 0) { \
        FREE_FN(this->entries); \
        this->entries = NULL; \
        this->index = NULL; \
        this->entries_capacity = 0; \
        this->used = 0; \
        this->free_head = TDICT_NONE; \
        this->dim = TDICT_DEFAULT_DIM; \
        return true; \
    } \
    uint32_t new_dim = 1; \
    while (((1ULL << new_dim) / 2ULL) < 2ULL * this->count) { \
        new_dim++; \
    } \
    if (new_dim >= this->dim) return false; \
    const uint64_t new_entries_capacity = (1ULL << new_dim) / 2ULL; \
    NAME##_entry *new_entries = MALLOC_FN( \
        sizeof(NAME##_entry) * new_entries_capacity + sizeof(int32_t) * (1ULL << new_dim) \
    ); \
    if (!new_entries) return false; \
    uint64_t new_used = 0; \
    for (uint64_t pos = 0; pos < this->used; pos++) { \
        if (this->entries[pos].occupied) { \
            new_entries[new_used] = this->entries[pos]; \
            new_entries[new_used].next_free = TDICT_NONE; \
            new_used++; \
        } \
    } \
    FREE_FN(this->entries); \
    this->entries = new_entries; \
    this->index = (int32_t *)(new_entries + new_entries_capacity); \
    this->entries_capacity = new_entries_capacity; \
    this->used = new_used; \
    this->dim = new_dim; \
    this->free_head = TDICT_NONE; \
    NAME##_index_reset(this); \
    for (uint64_t pos = 0; pos < this->used; pos++) { \
        NAME##_index_place(this, (int32_t)pos); \
    } \
    return true; \
} \
\
static inline NAME##_iterator NAME##_begin(const NAME *this) { \
    (void)this; \
    return (NAME##_iterator){ .position = 0 }; \
} \
\
static inline bool NAME##_next(const NAME *this, NAME##_iterator *it, NAME##_node *node) { \
    while (it->position < this->used) { \
        const NAME##_entry *e = &this->entries[it->position++]; \
        if (e->occupied) { \
            node->key = &e->key; \
            node->value = e->value; \
            return true; \
        } \
    } \
    return false; \
}

#endif //SIMPLEOS_SHARED_TDICT_H
