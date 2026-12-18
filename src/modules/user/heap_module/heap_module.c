#include "heap_module.h"

#include "../../../lib/limits.h"
#include "../../../lib/tlsf/tlsf.h"
#include "../../core/panic_module/panic_module.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"


#define HEAP_MODULE_MIN_POOL_PAGES 16


struct heap_pool {
    struct heap_pool *next;
    uint64_t pages_num;
};


static void heap_module_on_create();
static void heap_module_on_destroy();
const struct user_module_vtable heap_module_vtable = {
    .base.name = "heap",
    .base.on_create = heap_module_on_create,
    .base.on_destroy = heap_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct heap_module {
    struct user_module base;

    tlsf_t tlsf;
    struct heap_pool *pools;
} heap_module;


static bool heap_module_add_size(uint64_t *value, const uint64_t addition) {
    if (*value > UINT64_MAX - addition) {
        return false;
    }
    *value += addition;
    return true;
}


static bool heap_module_choose_pool_pages(const uint64_t allocation_size, uint64_t *pages_num) {
    uint64_t required = allocation_size;
    if (!heap_module_add_size(&required, sizeof(struct heap_pool)) ||
        !heap_module_add_size(&required, tlsf_pool_overhead()) ||
        !heap_module_add_size(&required, tlsf_alloc_overhead()) ||
        !heap_module_add_size(&required, tlsf_align_size() - 1) ||
        (heap_module.tlsf == NULL && !heap_module_add_size(&required, tlsf_size())) ||
        required > UINT64_MAX - (MPAGE_SIZE - 1)) {
        return false;
    }

    const uint64_t required_pages = (required + MPAGE_SIZE - 1) / MPAGE_SIZE;
    // Keep the whole buddy allocation visible to TLSF rather than hiding a rounded-off tail.
    uint64_t result = HEAP_MODULE_MIN_POOL_PAGES;
    while (result < required_pages) {
        if (result > UINT64_MAX / 2) {
            return false;
        }
        result *= 2;
    }
    *pages_num = result;
    return true;
}


static bool heap_module_grow(const uint64_t allocation_size) {
    uint64_t pages_num;
    if (!heap_module_choose_pool_pages(allocation_size, &pages_num) ||
        pages_num > UINT64_MAX / MPAGE_SIZE) {
        return false;
    }

    const uint64_t bytes = pages_num * MPAGE_SIZE;
    const uint64_t payload_bytes = bytes - sizeof(struct heap_pool);
    const uint64_t pool_bytes = heap_module.tlsf == NULL ? payload_bytes - tlsf_size() : payload_bytes;
    if (pool_bytes > tlsf_block_size_max()) {
        return false;
    }

    struct heap_pool *pool = memory_module_reserve_pages(pages_num);
    if (pool == NULL) {
        return false;
    }
    void *payload = pool + 1;

    if (heap_module.tlsf == NULL) {
        heap_module.tlsf = tlsf_create_with_pool(payload, payload_bytes);
        if (heap_module.tlsf == NULL) {
            memory_module_free_pages(pool, pages_num);
            return false;
        }
    }
    else if (tlsf_add_pool(heap_module.tlsf, payload, payload_bytes) == NULL) {
        memory_module_free_pages(pool, pages_num);
        return false;
    }

    pool->next = heap_module.pools;
    pool->pages_num = pages_num;
    heap_module.pools = pool;
    return true;
}


static void heap_module_on_create() {
    heap_module.tlsf = NULL;
    heap_module.pools = NULL;
}
static void heap_module_on_destroy() {
    if (heap_module.tlsf != NULL) {
        tlsf_destroy(heap_module.tlsf);
    }

    struct heap_pool *pool = heap_module.pools;
    while (pool != NULL) {
        struct heap_pool *next = pool->next;
        if (!memory_module_free_pages(pool, pool->pages_num)) {
            PANIC(heap_module_vtable.base.name, "Unable to release heap pool at %p (%llu pages)", pool, pool->pages_num);
        }
        pool = next;
    }
    heap_module.tlsf = NULL;
    heap_module.pools = NULL;
}


void *heap_module_allocate(const uint64_t size) {
    if (size == 0 || size > tlsf_block_size_max()) {
        return NULL;
    }

    if (heap_module.tlsf != NULL) {
        void *pointer = tlsf_malloc(heap_module.tlsf, size);
        if (pointer != NULL) {
            return pointer;
        }
    }

    if (!heap_module_grow(size)) {
        return NULL;
    }
    return tlsf_malloc(heap_module.tlsf, size);
}
void heap_module_free(void *pointer) {
    if (pointer == NULL) {
        return;
    }
    if (heap_module.tlsf == NULL) {
        PANIC(heap_module_vtable.base.name, "Attempt to free %p without an initialized heap", pointer);
    }
    tlsf_free(heap_module.tlsf, pointer);
}
