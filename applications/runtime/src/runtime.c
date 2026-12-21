#include <simpleos/runtime.h>
#include <errno.h>
#include <kernel/kernel.h>
#include <unistd.h>


static const api *current_api;
static uint64_t current_pid;


typedef struct sbrk_region {
    struct sbrk_region *next;
} sbrk_region;
static sbrk_region *sbrk_regions;


int main();


void _start(const struct task_start_args *args)
{
    if (args == NULL || args->magick != TASK_START_ARGS_MAGIC || args->version != TASK_START_ARGS_VERSION || args->api == NULL) {
        return;
    }

    current_api = args->api;
    current_pid = args->pid;

    main();

    while (sbrk_regions) {
        sbrk_region *region = sbrk_regions;
        sbrk_regions = region->next;
        simpleos_memory_free_pages(region);
    }
}


void *sbrk(const ptrdiff_t __incr)
{
    if (__incr <= 0) {
        errno = ENOMEM;
        return (void*)-1;
    }

    const uint64_t bytes = (uint64_t)__incr + sizeof(sbrk_region);
    const uint64_t pages_num = (bytes + MPAGE_SIZE - 1) / MPAGE_SIZE;
    sbrk_region *region = simpleos_memory_allocate_pages(pages_num);
    if (region == NULL) {
        errno = ENOMEM;
        return (void*)-1;
    }

    /* AMD64 Picolibc expects 8 mod 16 here; the leading word links task-owned regions. */
    region->next = sbrk_regions;
    sbrk_regions = region;
    return region + 1;
}


bool simpleos_display_book_tab(const uint64_t tab)
{
    return current_api->display_book_tab(current_pid, tab);
}
bool simpleos_display_release_tab(const uint64_t tab)
{
    return current_api->display_release_tab(current_pid, tab);
}
bool simpleos_console_print(const uint64_t tab, const char *message, const uint32_t color)
{
    return current_api->console_print(current_pid, tab, message, color);
}
bool simpleos_console_flush(const uint64_t tab)
{
    return current_api->console_flush(current_pid, tab);
}
bool simpleos_console_set_bg_color(const uint64_t tab, const uint32_t color)
{
    return current_api->console_set_bg_color(current_pid, tab, color);
}
uint32_t simpleos_graphics_width()
{
    return current_api->graphics_width();
}
uint32_t simpleos_graphics_height()
{
    return current_api->graphics_height();
}
uint32_t simpleos_graphics_pitch()
{
    return current_api->graphics_pitch();
}
uint64_t simpleos_graphics_size()
{
    return current_api->graphics_size();
}
bool simpleos_graphics_put_pixels(const uint64_t tab, const uint32_t *bb)
{
    return current_api->graphics_put_pixels(current_pid, tab, bb);
}
void *simpleos_memory_allocate_pages(const uint64_t pages_num)
{
    return current_api->memory_allocate_pages(pages_num);
}
void simpleos_memory_free_pages(void *ptr)
{
    current_api->memory_free_pages(ptr);
}
void simpleos_random_next(const uint64_t size, void *output)
{
    current_api->random_next(size, output);
}