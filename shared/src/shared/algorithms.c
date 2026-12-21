//
// Created by nikita on 12.12.2026.
//


#include "shared/algorithms.h"
#include "shared/memory.h"


static void qsort_swap(void *a, void *b, const uint64_t element_size) {
    uint8_t tmp[element_size];
    memcpy(tmp, a, element_size);
    memcpy(a, b, element_size);
    memcpy(b, tmp, element_size);
}
void qsort(void *base, const uint64_t len, const uint64_t element_size, int32_t (*cmp)(const void *, const void *)) {
    if (len < 2) {
        return;
    }

    uint8_t *arr = base;
    uint64_t i = 0;

    for (uint64_t j = 0; j < len - 1; j++) {
        if (cmp(arr + j * element_size, arr + (len - 1) * element_size) < 0) {
            if (i != j) {
                qsort_swap(arr + i * element_size, arr + j * element_size, element_size);
            }
            i++;
        }
    }

    if (i != len - 1) {
        qsort_swap(arr + i * element_size, arr + (len - 1) * element_size, element_size);
    }

    qsort(arr, i, element_size, cmp);
    qsort(arr + (i + 1) * element_size, len - i - 1, element_size, cmp);
}
