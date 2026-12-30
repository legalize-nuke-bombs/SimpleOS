#pragma once

#include <kernel/input/pic_key_code.h>
#include <shared/types.h>

typedef struct input_key {
    enum pic_key_code code;
    char key;
    bool down;
    bool repeat;
} input_key;
