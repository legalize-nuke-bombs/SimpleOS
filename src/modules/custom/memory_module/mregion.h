//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MREGION_H
#define SIMPLEOS_MREGION_H

#include "../../../lib/types.h"

typedef struct {
    uint64_t begin;
    uint64_t pages;
} mregion;

#endif //SIMPLEOS_MREGION_H
