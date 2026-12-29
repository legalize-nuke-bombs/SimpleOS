#pragma once

#include "event_unreliable_type.h"
#include "event_key.h"
#include "event_tab_switched.h"

typedef struct {
    event_unreliable_type type;
    union {
        event_key key;
        event_tab_switched tab_switched;
    };
} event_unreliable;
