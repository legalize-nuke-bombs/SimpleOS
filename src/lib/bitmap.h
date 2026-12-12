//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_BITMAP_H
#define SIMPLEOS_BITMAP_H

#include "types.h"

typedef struct {
    uint8_t *data;
    uint64_t size;
} bitmap;


void bitmap_set(const bitmap *this, uint64_t idx, bool value);
bool bitmap_get(const bitmap *this, uint64_t idx);

void bitmap_set_range(const bitmap *this, uint64_t start, uint64_t end, bool value);


#endif //SIMPLEOS_BITMAP_H
