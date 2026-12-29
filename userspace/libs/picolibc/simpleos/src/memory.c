#include <simple_runtime/state.h>
#include <errno.h>
#include <unistd.h>


void *sbrk(const ptrdiff_t __incr)
{
    if (__incr <= 0) {
        errno = ENOMEM;
        return (void*)-1;
    }

    const uint64_t bytes = (uint64_t)__incr + sizeof(uint64_t);
    const uint64_t pages_num = (bytes + MPAGE_SIZE - 1) / MPAGE_SIZE;
    uint8_t *region = state.api->memory_allocate_pages(pages_num);
    if (region == NULL) {
        errno = ENOMEM;
        return (void*)-1;
    }

    /* AMD64 Picolibc expects 8 mod 16 here; the kernel owns the page-aligned base. */
    return region + sizeof(uint64_t);
}
