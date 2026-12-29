#pragma once

#include <stddef.h>

void *dlmalloc_backend_mmap(size_t *size);
int dlmalloc_backend_munmap(void *pointer, size_t size);
_Noreturn void dlmalloc_backend_abort();
