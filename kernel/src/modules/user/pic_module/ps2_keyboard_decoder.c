#include "ps2_keyboard_decoder.h"


#define SET1_EXTENDED_PREFIX 0xE0
#define SET1_PAUSE_PREFIX 0xE1
#define SET1_PAUSE_TAIL_SIZE 5
#define SET1_RELEASE_MASK 0x80
#define SET1_MAKE_MASK 0x7F


static bool ps2_keyboard_decoder_key_code_valid(uint8_t key_code);


void ps2_keyboard_decoder_create(ps2_keyboard_decoder *this) {
    if (this == nullptr) {
        return;
    }
    *this = (ps2_keyboard_decoder){0};
}
void ps2_keyboard_decoder_destroy(ps2_keyboard_decoder *this) {
    if (this == nullptr) {
        return;
    }
    *this = (ps2_keyboard_decoder){0};
}


bool ps2_keyboard_decoder_decode(ps2_keyboard_decoder *this, const uint8_t raw_code, ps2_keyboard_event *event) {
    if (this == nullptr || event == nullptr) {
        return false;
    }
    if (this->pause_bytes_remaining) {
        this->pause_bytes_remaining--;
        return false;
    }
    if (raw_code == SET1_PAUSE_PREFIX) {
        this->pause_bytes_remaining = SET1_PAUSE_TAIL_SIZE;
        this->extended_prefix = false;
        return false;
    }
    if (raw_code == SET1_EXTENDED_PREFIX) {
        this->extended_prefix = true;
        return false;
    }
    if (raw_code > SET1_EXTENDED_PREFIX) {
        this->extended_prefix = false;
        return false;
    }

    const bool extended = this->extended_prefix;
    this->extended_prefix = false;
    const bool down = (raw_code & SET1_RELEASE_MASK) == 0;
    uint8_t key_code = raw_code & SET1_MAKE_MASK;
    if (extended) {
        key_code |= SET1_RELEASE_MASK;
    }
    if (!ps2_keyboard_decoder_key_code_valid(key_code)) {
        return false;
    }

    *event = (ps2_keyboard_event){
        .code = (enum pic_key_code)key_code,
        .down = down,
    };
    return true;
}


static bool ps2_keyboard_decoder_key_code_valid(const uint8_t key_code) {
    if (key_code >= PIC_KEY_ESC && key_code <= PIC_KEY_KP_DOT) {
        return true;
    }
    if (key_code >= PIC_KEY_ISO_BACKSLASH && key_code <= PIC_KEY_F12) {
        return true;
    }

    switch (key_code) {
        case PIC_KEY_MEDIA_PREV:
        case PIC_KEY_MEDIA_NEXT:
        case PIC_KEY_KP_ENTER:
        case PIC_KEY_RCTRL:
        case PIC_KEY_MEDIA_MUTE:
        case PIC_KEY_CALC:
        case PIC_KEY_MEDIA_PLAY:
        case PIC_KEY_MEDIA_STOP:
        case PIC_KEY_VOLUME_DOWN:
        case PIC_KEY_VOLUME_UP:
        case PIC_KEY_WWW_HOME:
        case PIC_KEY_KP_SLASH:
        case PIC_KEY_PRINTSCREEN:
        case PIC_KEY_RALT:
        case PIC_KEY_HOME:
        case PIC_KEY_UP:
        case PIC_KEY_PAGEUP:
        case PIC_KEY_LEFT:
        case PIC_KEY_RIGHT:
        case PIC_KEY_END:
        case PIC_KEY_DOWN:
        case PIC_KEY_PAGEDOWN:
        case PIC_KEY_INSERT:
        case PIC_KEY_DELETE:
        case PIC_KEY_LWIN:
        case PIC_KEY_RWIN:
        case PIC_KEY_MENU:
        case PIC_KEY_POWER:
        case PIC_KEY_SLEEP:
        case PIC_KEY_WAKE:
            return true;
        default:
            return false;
    }
}
