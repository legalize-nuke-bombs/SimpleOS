//
// Created by nikita on 12.12.2026.
//

#include "algorithms.h"
#include "algorithms/musl/qsort_r.h"


struct qsort_adapter {
    int32_t (*cmp)(const void *, const void *);
};


static int32_t qsort_adapter_compare(const void *a, const void *b, void *user);


void qsort(void *base, const uint64_t len, const uint64_t element_size, int32_t (*cmp)(const void *, const void *)) {
    if (base == nullptr || cmp == nullptr || element_size == 0 || len < 2) {
        return;
    }
    struct qsort_adapter adapter = {cmp};
    __qsort_r(base, len, element_size, qsort_adapter_compare, &adapter);
}


static int32_t qsort_adapter_compare(const void *a, const void *b, void *user) {
    const struct qsort_adapter *adapter = user;
    return adapter->cmp(a, b);
}
