#pragma once

#include "event_reliable_type.h"
#include "event_files_shared.h"

typedef struct {
    event_reliable_type type;
    union {
        event_files_shared files_shared;
    };
} event_reliable;
