#include "heap_module.h"

#include "tlsf/tlsf.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "../memory_module/mpage.h"
#include "tlsf_pool.h"
#include <shared/memory.h>
#include <shared/cpu.h>


#define HEAP_MODULE_POOL_SIZE (16 * MPAGE_SIZE)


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
    tlsf_pool *pools;
} heap_module;






static void heap_module_track_pool(tlsf_pool *pool);

static void heap_module_on_create() {
    tlsf_pool *pool = tlsf_pool_create(HEAP_MODULE_POOL_SIZE);
    if (pool) {
        heap_module_track_pool(pool);
        heap_module.tlsf = tlsf_create_with_pool(tlsf_pool_memory(pool), tlsf_pool_memory_size(pool));
    }
    if (!heap_module.tlsf) {
        PANIC(heap_module_vtable.base.name, "Failed to create init pool");
        return;
    }
}
static void heap_module_on_destroy() {
    tlsf_destroy(heap_module.tlsf);

    tlsf_pool *pool = heap_module.pools;
    while (pool) {
        tlsf_pool *next = pool->next;
        if (!tlsf_pool_destroy(pool)) {
            PANIC(heap_module_vtable.base.name, "Failed to release pool at %p (%llu pages)", pool, (unsigned long long)pool->pages_num);
            return;
        }
        pool = next;
    }

    heap_module.tlsf = NULL;
    heap_module.pools = NULL;
}


static bool heap_module_add_pool();
void* heap_module_allocate(const uint64_t size) {
    if (size == 0) {
        return NULL;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    void *pointer = NULL;
    if (size >= MPAGE_SIZE) {
        const uint64_t pages_num = size / MPAGE_SIZE + (size % MPAGE_SIZE != 0);
        pointer = memory_module_allocate_pages(pages_num, false);
        goto done;
    }

    pointer = tlsf_malloc(heap_module.tlsf, size);
    if (pointer == NULL && heap_module_add_pool()) {
        pointer = tlsf_malloc(heap_module.tlsf, size);
    }

done:
    cpu_interrupts_restore(interrupt_flags);
    return pointer;
}
void* heap_module_allocate0(const uint64_t size) {
    void *ptr = heap_module_allocate(size);
    if (ptr == NULL) {
        return NULL;
    }
    memset(ptr, 0, size);
    return ptr;
}
void heap_module_free(void *pointer) {
    if (pointer == NULL) {
        return;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (!memory_module_free_pages(pointer)) {
        tlsf_free(heap_module.tlsf, pointer);
    }
    cpu_interrupts_restore(interrupt_flags);
}


static void heap_module_track_pool(tlsf_pool *pool) {
    pool->next = heap_module.pools;
    heap_module.pools = pool;
}
static bool heap_module_add_pool() {
    tlsf_pool *pool = tlsf_pool_create(HEAP_MODULE_POOL_SIZE);
    if (!pool) {
        return false;
    }

    heap_module_track_pool(pool);
    return tlsf_add_pool(heap_module.tlsf, tlsf_pool_memory(pool), tlsf_pool_memory_size(pool));
}