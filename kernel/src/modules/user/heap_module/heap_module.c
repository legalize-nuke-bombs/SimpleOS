#include "heap_module.h"

#include "modules/core/panic_module/panic_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <shared/cpu.h>
#include <shared/dlmalloc.h>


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

    mspace space;
} heap_module;


static void heap_module_on_create() {
    heap_module.space = create_mspace(0, 0);
    if (heap_module.space == NULL) {
        PANIC(heap_module_vtable.base.name, "Failed to create heap space");
        return;
    }
    mspace_track_large_chunks(heap_module.space, 1);
}
static void heap_module_on_destroy() {
    destroy_mspace(heap_module.space);
    heap_module.space = NULL;
}


void* heap_module_allocate(const uint64_t size) {
    if (size == 0) {
        return NULL;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    void *pointer = mspace_malloc(heap_module.space, size);
    cpu_interrupts_restore(interrupt_flags);
    return pointer;
}
void* heap_module_allocate0(const uint64_t size) {
    if (size == 0) {
        return NULL;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    void *pointer = mspace_calloc(heap_module.space, 1, size);
    cpu_interrupts_restore(interrupt_flags);
    return pointer;
}
void heap_module_free(void *pointer) {
    if (pointer == NULL) {
        return;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    mspace_free(heap_module.space, pointer);
    cpu_interrupts_restore(interrupt_flags);
}
