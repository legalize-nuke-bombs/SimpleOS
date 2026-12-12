//
// Created by nikita on 12.12.2026.
//

#include "bitmap.h"


void bitmap_set(const bitmap *this, const uint64_t idx, const bool value) {
    if (value) {
        this->data[idx / 8] |= (uint8_t)(1U << (idx % 8));
    }
    else {
        this->data[idx / 8] &= (uint8_t)~(1U << (idx % 8));
    }
}
bool bitmap_get(const bitmap *this, const uint64_t idx) {
    return (this->data[idx / 8] & (uint8_t)(1U << (idx % 8))) != 0;
}

void bitmap_set_range(const bitmap *this, const uint64_t start, const uint64_t end, const bool value) {
    for (uint64_t i = start; i < end; i++) {
        bitmap_set(this, i, value);
    }
}