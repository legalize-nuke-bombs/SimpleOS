//
// Created by nikita on 23.12.2026.
//

#pragma once

#include "event_type.h"
#include "event_key.h"
#include "event_tab_switched.h"
#include "event_files_shared.h"

typedef struct {
    event_type type;
    union {
        event_key key;
        event_tab_switched tab_switched;
        event_files_shared files_shared;
    };
} event;
