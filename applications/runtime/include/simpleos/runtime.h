#ifndef SIMPLEOS_RUNTIME_H
#define SIMPLEOS_RUNTIME_H

#include <stdbool.h>
#include <stdint.h>

bool simpleos_display_book_tab(uint64_t tab);
bool simpleos_display_release_tab(uint64_t tab);
bool simpleos_console_print(uint64_t tab, const char *message, uint32_t color);
bool simpleos_console_flush(uint64_t tab);
bool simpleos_console_set_bg_color(uint64_t tab, uint32_t color);
uint32_t simpleos_graphics_width();
uint32_t simpleos_graphics_height();
uint32_t simpleos_graphics_pitch();
uint64_t simpleos_graphics_size();
bool simpleos_graphics_put_pixels(uint64_t tab, const uint32_t *bb);
void *simpleos_memory_allocate_pages(uint64_t pages_num);
void simpleos_memory_free_pages(void *ptr);
void simpleos_random_next(uint64_t size, void *output);

#endif
