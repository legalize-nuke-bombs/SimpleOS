#include <shared/dlmalloc/backend.h>

#include "heap_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/memory_module/memory_module.h"
#include <kernel/mpage.h>


void* dlmalloc_backend_mmap(size_t *size) {
    if (size == NULL || *size == 0 || *size % MPAGE_SIZE != 0) {
        return (void*)-1;
    }

    void *pointer = memory_module_allocate_pages(*size / MPAGE_SIZE, true);
    if (pointer == NULL) {
        return (void*)-1;
    }

    const uint64_t actual_size = memory_module_get_allocation_size(pointer);
    if (actual_size < *size || actual_size % MPAGE_SIZE != 0) {
        memory_module_free_pages(pointer);
        return (void*)-1;
    }

    *size = actual_size;
    return pointer;
}
int dlmalloc_backend_munmap(void *pointer, const size_t size) {
    if (pointer == NULL || size == 0 || size % MPAGE_SIZE != 0) {
        return -1;
    }
    return memory_module_free_pages_range(pointer, size) ? 0 : -1;
}
_Noreturn void dlmalloc_backend_abort() {
    PANIC(heap_module_vtable.base.name, "dlmalloc fatal error");
}
