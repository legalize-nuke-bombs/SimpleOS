#pragma once

#include "input_event_type.h"
#include "input_key.h"
#include "input_visibility.h"

typedef struct input_event {
    input_event_type type;
    union {
        input_key key;
        input_visibility visibility;
    };
} input_event;
