//
// Created by nikita on 23.12.2026.
//

#ifndef SIMPLEOS_EVENT_KEY_H
#define SIMPLEOS_EVENT_KEY_H

#include "../../pic_module/pic_key_code.h"
#include <shared/types.h>

typedef struct {
    enum pic_key_code code;
    char key;
    bool down;
    bool repeat;
} event_key;

#endif //SIMPLEOS_EVENT_KEY_H
