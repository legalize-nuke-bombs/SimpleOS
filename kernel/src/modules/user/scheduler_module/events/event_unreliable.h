#pragma once

#include "event_unreliable_type.h"
#include "event_unreliable_key.h"
#include "event_unreliable_tab_switched.h"

typedef struct {
    event_unreliable_type type;
    union {
        event_unreliable_key key;
        event_unreliable_tab_switched tab_switched;
    };
} event_unreliable;
