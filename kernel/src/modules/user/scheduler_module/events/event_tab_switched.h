//
// Created by nikita on 23.12.2026.
//

#pragma once

#include <shared/types.h>

typedef struct {
    bool old_tab_visible;
    uint64_t old_tab;

    bool new_tab_visible;
    uint64_t new_tab;
} event_tab_switched;
