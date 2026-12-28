#pragma once

#include <stddef.h>

void __qsort_r(void *base, size_t nel, size_t width, int (*cmp)(const void *, const void *, void *), void *arg);
