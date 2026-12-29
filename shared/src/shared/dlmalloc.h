#pragma once

#include <stddef.h>

typedef void *mspace;

struct mallinfo;

mspace create_mspace(size_t capacity, int locked);
size_t destroy_mspace(mspace space);
int mspace_track_large_chunks(mspace space, int enable);

void *mspace_malloc(mspace space, size_t size);
void mspace_free(mspace space, void *pointer);
void *mspace_calloc(mspace space, size_t count, size_t size);
void *mspace_realloc(mspace space, void *pointer, size_t size);
void *mspace_memalign(mspace space, size_t alignment, size_t size);
size_t mspace_usable_size(const void *pointer);
int mspace_trim(mspace space, size_t padding);
struct mallinfo mspace_mallinfo(mspace space);
int mspace_mallopt(int parameter, int value);
