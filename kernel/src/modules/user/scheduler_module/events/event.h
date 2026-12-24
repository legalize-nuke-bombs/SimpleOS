//
// Created by nikita on 23.12.2026.
//

#ifndef SIMPLEOS_EVENT_H
#define SIMPLEOS_EVENT_H

#include "event_type.h"
#include "event_key.h"
#include "event_tab_switched.h"

typedef struct {
    event_type type;
    union {
        event_key key;
        event_tab_switched tab_switched;
    };
} event;

#endif //SIMPLEOS_EVENT_H
