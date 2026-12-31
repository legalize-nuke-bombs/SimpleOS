#include <simple_runtime/state.h>
#include <kernel/memory/page_size.h>
#include <shared/dlmalloc.h>
#include <shared/dlmalloc/backend.h>
#include <errno.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


static mspace memory_space;


static mspace memory_get_space();


void *malloc(const size_t size) {
    const mspace space = memory_get_space();
    if (space == nullptr) {
        errno = ENOMEM;
        return nullptr;
    }

    void *pointer = mspace_malloc(space, size);
    if (pointer == nullptr) {
        errno = ENOMEM;
    }
    return pointer;
}
void free(void *pointer) {
    if (memory_space != nullptr) {
        mspace_free(memory_space, pointer);
    }
}
void *calloc(const size_t count, const size_t size) {
    const mspace space = memory_get_space();
    if (space == nullptr) {
        errno = ENOMEM;
        return nullptr;
    }

    void *pointer = mspace_calloc(space, count, size);
    if (pointer == nullptr) {
        errno = ENOMEM;
    }
    return pointer;
}
void *realloc(void *pointer, const size_t size) {
    const mspace space = memory_get_space();
    if (space == nullptr) {
        errno = ENOMEM;
        return nullptr;
    }

    void *result = mspace_realloc(space, pointer, size);
    if (result == nullptr) {
        errno = ENOMEM;
    }
    return result;
}
void *memalign(const size_t alignment, const size_t size) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        errno = EINVAL;
        return nullptr;
    }

    const mspace space = memory_get_space();
    if (space == nullptr) {
        errno = ENOMEM;
        return nullptr;
    }

    void *pointer = mspace_memalign(space, alignment, size);
    if (pointer == nullptr) {
        errno = ENOMEM;
    }
    return pointer;
}
int posix_memalign(void **output, const size_t alignment, const size_t size) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0 || alignment % sizeof(void*) != 0) {
        return EINVAL;
    }

    const mspace space = memory_get_space();
    if (space == nullptr) {
        return ENOMEM;
    }

    void *pointer = mspace_memalign(space, alignment, size);
    if (pointer == nullptr) {
        return ENOMEM;
    }
    *output = pointer;
    return 0;
}
void cfree(void *pointer) {
    free(pointer);
}


size_t malloc_usable_size(void *pointer) {
    return pointer == nullptr || memory_space == nullptr ? 0 : mspace_usable_size(pointer);
}
struct mallinfo mallinfo() {
    struct mallinfo result = {0};
    const mspace space = memory_get_space();
    if (space != nullptr) {
        result = mspace_mallinfo(space);
    }
    return result;
}
void malloc_stats() {
    const struct mallinfo info = mallinfo();
    fprintf(stderr, "max system bytes = %10zu\n", info.usmblks);
    fprintf(stderr, "system bytes     = %10zu\n", info.arena + info.hblkhd);
    fprintf(stderr, "in use bytes     = %10zu\n", info.uordblks);
    fprintf(stderr, "free blocks      = %10zu\n", info.ordblks);
    fprintf(stderr, "free bytes       = %10zu\n", info.fordblks);
}
int mallopt(const int parameter, const int value) {
    const mspace space = memory_get_space();
    return space == nullptr ? 0 : mspace_mallopt(parameter, value);
}
int malloc_trim(const size_t padding) {
    return memory_space == nullptr ? 0 : mspace_trim(memory_space, padding);
}


int getpagesize() {
    return MEMORY_PAGE_SIZE;
}
void *valloc(const size_t size) {
    return memalign(MEMORY_PAGE_SIZE, size);
}
void *pvalloc(const size_t size) {
    if (size > SIZE_MAX - (MEMORY_PAGE_SIZE - 1)) {
        errno = ENOMEM;
        return nullptr;
    }
    return valloc((size + MEMORY_PAGE_SIZE - 1) / MEMORY_PAGE_SIZE * MEMORY_PAGE_SIZE);
}


void* dlmalloc_backend_mmap(size_t *size) {
    if (size == nullptr || *size == 0 || *size % MEMORY_PAGE_SIZE) {
        return (void*)-1;
    }

    void *pointer = state.api->memory_allocate_pages(*size / MEMORY_PAGE_SIZE);
    if (pointer == nullptr) {
        return (void*)-1;
    }

    const uint64_t actual_size = state.api->memory_get_allocation_size(pointer);
    if (actual_size < *size || actual_size % MEMORY_PAGE_SIZE) {
        state.api->memory_free_pages(pointer);
        return (void*)-1;
    }

    *size = actual_size;
    return pointer;
}
int dlmalloc_backend_munmap(void *pointer, const size_t size) {
    if (pointer == nullptr || size == 0 || size % MEMORY_PAGE_SIZE) {
        return -1;
    }
    return state.api->memory_free_pages_range(pointer, size) ? 0 : -1;
}
_Noreturn void dlmalloc_backend_abort() {
    abort();
}


static mspace memory_get_space() {
    if (memory_space == nullptr) {
        memory_space = create_mspace(0, 0);
        if (memory_space != nullptr) {
            mspace_track_large_chunks(memory_space, 1);
        }
    }
    return memory_space;
}
