#pragma once

#include <shared/types.h>


#define PIT_FREQUENCY_DEFAULT 100


typedef struct pit {
    uint64_t period_ns;
} pit;


void pit_create(pit *this);
void pit_destroy(pit *this);
bool pit_set_frequency(pit *this, uint64_t frequency);
