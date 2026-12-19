//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_SHARED_ALGORITHMS_H
#define SIMPLEOS_SHARED_ALGORITHMS_H

#include "types.h"

void qsort(void *base, uint64_t len, uint64_t element_size, int32_t (*cmp)(const void *, const void *));

#endif //SIMPLEOS_SHARED_ALGORITHMS_H
