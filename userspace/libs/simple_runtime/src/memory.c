#include "state.h"
#include <errno.h>
#include <stddef.h>
#include <unistd.h>


void *sbrk(const ptrdiff_t increment)
{
    if (increment <= 0) {
        errno = ENOMEM;
        return (void*)-1;
    }

    const uint64_t bytes = (uint64_t)increment + sizeof(uint64_t);
    const uint64_t pages_num = (bytes + MPAGE_SIZE - 1) / MPAGE_SIZE;
    uint8_t *region = state.api->memory_allocate_pages(pages_num);
    if (region == NULL) {
        errno = ENOMEM;
        return (void*)-1;
    }

    /* AMD64 Picolibc expects 8 mod 16 here; the kernel owns the page-aligned base. */
    return region + sizeof(uint64_t);
}
