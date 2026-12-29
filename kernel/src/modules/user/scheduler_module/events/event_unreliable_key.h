#pragma once

#include "../../pic_module/pic_key_code.h"
#include <shared/types.h>

typedef struct {
    enum pic_key_code code;
    char key;
    bool down;
    bool repeat;
} event_unreliable_key;
