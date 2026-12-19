#include "tlsf_pool.h"

#include "modules/user/memory_module/memory_module.h"
#include "modules/user/memory_module/mpage.h"


static tlsf_pool *tlsf_pool_reserve(const uint64_t pages_num) {
    tlsf_pool *this = memory_module_reserve_pages(pages_num);
    if (!this) {
        return NULL;
    }

    this->next = NULL;
    this->pages_num = pages_num;
    return this;
}


tlsf_pool *tlsf_pool_create(const uint64_t size) {
    if (size <= sizeof(tlsf_pool)) {
        return NULL;
    }

    uint64_t pages_num = 1;
    // Powers of two keep the whole buddy allocation visible through the pool.
    while (pages_num * MPAGE_SIZE < size) {
        pages_num *= 2;
    }
    return tlsf_pool_reserve(pages_num);
}


bool tlsf_pool_destroy(tlsf_pool *this) {
    return memory_module_free_pages(this, this->pages_num);
}


void *tlsf_pool_memory(tlsf_pool *this) {
    return this + 1;
}
uint64_t tlsf_pool_memory_size(const tlsf_pool *this) {
    return this->pages_num * MPAGE_SIZE - sizeof(tlsf_pool);
}
