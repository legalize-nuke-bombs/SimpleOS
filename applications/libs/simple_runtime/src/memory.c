#include "memory.h"
#include "state.h"
#include <errno.h>
#include <stddef.h>
#include <unistd.h>


typedef struct sbrk_region {
    struct sbrk_region *next;
} sbrk_region;

static sbrk_region *sbrk_regions;


void *sbrk(const ptrdiff_t increment)
{
    if (increment <= 0) {
        errno = ENOMEM;
        return (void*)-1;
    }

    const uint64_t bytes = (uint64_t)increment + sizeof(sbrk_region);
    const uint64_t pages_num = (bytes + MPAGE_SIZE - 1) / MPAGE_SIZE;
    sbrk_region *region = state.api->memory_allocate_pages(pages_num);
    if (region == NULL) {
        errno = ENOMEM;
        return (void*)-1;
    }

    /* AMD64 Picolibc expects 8 mod 16 here; the leading word links task-owned regions. */
    region->next = sbrk_regions;
    sbrk_regions = region;
    return region + 1;
}


void memory_release_all()
{
    while (sbrk_regions != NULL) {
        sbrk_region *region = sbrk_regions;
        sbrk_regions = region->next;
        state.api->memory_free_pages(region);
    }
}
