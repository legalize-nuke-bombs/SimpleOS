#pragma once

#include <shared/types.h>
#include <kernel/input/pic_key_code.h>


typedef struct ps2_keyboard_decoder {
    bool extended_prefix;
    uint8_t pause_bytes_remaining;
} ps2_keyboard_decoder;

typedef struct ps2_keyboard_event {
    enum pic_key_code code;
    bool down;
} ps2_keyboard_event;


void ps2_keyboard_decoder_create(ps2_keyboard_decoder *this);
void ps2_keyboard_decoder_destroy(ps2_keyboard_decoder *this);
bool ps2_keyboard_decoder_decode(ps2_keyboard_decoder *this, uint8_t raw_code, ps2_keyboard_event *event);
