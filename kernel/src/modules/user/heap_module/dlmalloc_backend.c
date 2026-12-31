#include <shared/dlmalloc/backend.h>

#include "heap_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <kernel/memory/page_size.h>


void* dlmalloc_backend_mmap(size_t *size) {
    if (size == nullptr || *size == 0 || *size % MEMORY_PAGE_SIZE) {
        return (void*)-1;
    }

    void *pointer = memory_module_allocate_pages(*size / MEMORY_PAGE_SIZE, true);
    if (pointer == nullptr) {
        return (void*)-1;
    }

    const uint64_t actual_size = memory_module_get_allocation_size(pointer);
    if (actual_size < *size || actual_size % MEMORY_PAGE_SIZE) {
        memory_module_free_pages(pointer);
        return (void*)-1;
    }

    *size = actual_size;
    return pointer;
}
int dlmalloc_backend_munmap(void *pointer, const size_t size) {
    if (pointer == nullptr || size == 0 || size % MEMORY_PAGE_SIZE) {
        return -1;
    }
    return memory_module_free_pages_range(pointer, size) ? 0 : -1;
}
_Noreturn void dlmalloc_backend_abort() {
    PANIC(heap_module_vtable.base.name, "dlmalloc fatal error");
}
