//
// Created by nikita on 23.12.2026.
//

#ifndef SIMPLEOS_EVENT_TAB_SWITCHED_H
#define SIMPLEOS_EVENT_TAB_SWITCHED_H

#include <shared/types.h>

typedef struct {
    bool old_tab_visible;
    uint64_t old_tab;

    bool new_tab_visible;
    uint64_t new_tab;
} event_tab_switched;

#endif //SIMPLEOS_EVENT_TAB_SWITCHED_H
