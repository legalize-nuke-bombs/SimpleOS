#ifndef SIMPLEOS_TLSF_POOL_H
#define SIMPLEOS_TLSF_POOL_H

#include "../../../lib/types.h"


typedef struct tlsf_pool {
    struct tlsf_pool *next;
    uint64_t pages_num;
} tlsf_pool;


tlsf_pool *tlsf_pool_create(uint64_t size);
bool tlsf_pool_destroy(tlsf_pool *this);

void *tlsf_pool_memory(tlsf_pool *this);
uint64_t tlsf_pool_memory_size(const tlsf_pool *this);

#endif // SIMPLEOS_TLSF_POOL_H
