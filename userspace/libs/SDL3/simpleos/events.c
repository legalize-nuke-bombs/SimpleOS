#include "video.h"
#include <simple_runtime.h>
#include <kernel/fs/file_error.h>


static SDL_Window *SIMPLEOS_CurrentWindow(SDL_WindowID id);
static void SIMPLEOS_ApplyVisibility(SDL_WindowID id, bool visible);


static SDL_Scancode SIMPLEOS_MapKey(const enum pic_key_code code) {
    static const SDL_Scancode keymap[PIC_KEY_MAX] = {
        [PIC_KEY_ESC] = SDL_SCANCODE_ESCAPE,
        [PIC_KEY_1] = SDL_SCANCODE_1,
        [PIC_KEY_2] = SDL_SCANCODE_2,
        [PIC_KEY_3] = SDL_SCANCODE_3,
        [PIC_KEY_4] = SDL_SCANCODE_4,
        [PIC_KEY_5] = SDL_SCANCODE_5,
        [PIC_KEY_6] = SDL_SCANCODE_6,
        [PIC_KEY_7] = SDL_SCANCODE_7,
        [PIC_KEY_8] = SDL_SCANCODE_8,
        [PIC_KEY_9] = SDL_SCANCODE_9,
        [PIC_KEY_0] = SDL_SCANCODE_0,
        [PIC_KEY_MINUS] = SDL_SCANCODE_MINUS,
        [PIC_KEY_EQUALS] = SDL_SCANCODE_EQUALS,
        [PIC_KEY_BACKSPACE] = SDL_SCANCODE_BACKSPACE,
        [PIC_KEY_TAB] = SDL_SCANCODE_TAB,
        [PIC_KEY_Q] = SDL_SCANCODE_Q,
        [PIC_KEY_W] = SDL_SCANCODE_W,
        [PIC_KEY_E] = SDL_SCANCODE_E,
        [PIC_KEY_R] = SDL_SCANCODE_R,
        [PIC_KEY_T] = SDL_SCANCODE_T,
        [PIC_KEY_Y] = SDL_SCANCODE_Y,
        [PIC_KEY_U] = SDL_SCANCODE_U,
        [PIC_KEY_I] = SDL_SCANCODE_I,
        [PIC_KEY_O] = SDL_SCANCODE_O,
        [PIC_KEY_P] = SDL_SCANCODE_P,
        [PIC_KEY_LBRACKET] = SDL_SCANCODE_LEFTBRACKET,
        [PIC_KEY_RBRACKET] = SDL_SCANCODE_RIGHTBRACKET,
        [PIC_KEY_ENTER] = SDL_SCANCODE_RETURN,
        [PIC_KEY_LCTRL] = SDL_SCANCODE_LCTRL,
        [PIC_KEY_A] = SDL_SCANCODE_A,
        [PIC_KEY_S] = SDL_SCANCODE_S,
        [PIC_KEY_D] = SDL_SCANCODE_D,
        [PIC_KEY_F] = SDL_SCANCODE_F,
        [PIC_KEY_G] = SDL_SCANCODE_G,
        [PIC_KEY_H] = SDL_SCANCODE_H,
        [PIC_KEY_J] = SDL_SCANCODE_J,
        [PIC_KEY_K] = SDL_SCANCODE_K,
        [PIC_KEY_L] = SDL_SCANCODE_L,
        [PIC_KEY_SEMICOLON] = SDL_SCANCODE_SEMICOLON,
        [PIC_KEY_APOSTROPHE] = SDL_SCANCODE_APOSTROPHE,
        [PIC_KEY_BACKTICK] = SDL_SCANCODE_GRAVE,
        [PIC_KEY_LSHIFT] = SDL_SCANCODE_LSHIFT,
        [PIC_KEY_BACKSLASH] = SDL_SCANCODE_BACKSLASH,
        [PIC_KEY_ISO_BACKSLASH] = SDL_SCANCODE_NONUSBACKSLASH,
        [PIC_KEY_Z] = SDL_SCANCODE_Z,
        [PIC_KEY_X] = SDL_SCANCODE_X,
        [PIC_KEY_C] = SDL_SCANCODE_C,
        [PIC_KEY_V] = SDL_SCANCODE_V,
        [PIC_KEY_B] = SDL_SCANCODE_B,
        [PIC_KEY_N] = SDL_SCANCODE_N,
        [PIC_KEY_M] = SDL_SCANCODE_M,
        [PIC_KEY_COMMA] = SDL_SCANCODE_COMMA,
        [PIC_KEY_PERIOD] = SDL_SCANCODE_PERIOD,
        [PIC_KEY_SLASH] = SDL_SCANCODE_SLASH,
        [PIC_KEY_RSHIFT] = SDL_SCANCODE_RSHIFT,
        [PIC_KEY_KP_ASTERISK] = SDL_SCANCODE_KP_MULTIPLY,
        [PIC_KEY_LALT] = SDL_SCANCODE_LALT,
        [PIC_KEY_SPACE] = SDL_SCANCODE_SPACE,
        [PIC_KEY_CAPSLOCK] = SDL_SCANCODE_CAPSLOCK,
        [PIC_KEY_F1] = SDL_SCANCODE_F1,
        [PIC_KEY_F2] = SDL_SCANCODE_F2,
        [PIC_KEY_F3] = SDL_SCANCODE_F3,
        [PIC_KEY_F4] = SDL_SCANCODE_F4,
        [PIC_KEY_F5] = SDL_SCANCODE_F5,
        [PIC_KEY_F6] = SDL_SCANCODE_F6,
        [PIC_KEY_F7] = SDL_SCANCODE_F7,
        [PIC_KEY_F8] = SDL_SCANCODE_F8,
        [PIC_KEY_F9] = SDL_SCANCODE_F9,
        [PIC_KEY_F10] = SDL_SCANCODE_F10,
        [PIC_KEY_NUMLOCK] = SDL_SCANCODE_NUMLOCKCLEAR,
        [PIC_KEY_SCROLLLOCK] = SDL_SCANCODE_SCROLLLOCK,
        [PIC_KEY_KP_7] = SDL_SCANCODE_KP_7,
        [PIC_KEY_KP_8] = SDL_SCANCODE_KP_8,
        [PIC_KEY_KP_9] = SDL_SCANCODE_KP_9,
        [PIC_KEY_KP_MINUS] = SDL_SCANCODE_KP_MINUS,
        [PIC_KEY_KP_4] = SDL_SCANCODE_KP_4,
        [PIC_KEY_KP_5] = SDL_SCANCODE_KP_5,
        [PIC_KEY_KP_6] = SDL_SCANCODE_KP_6,
        [PIC_KEY_KP_PLUS] = SDL_SCANCODE_KP_PLUS,
        [PIC_KEY_KP_1] = SDL_SCANCODE_KP_1,
        [PIC_KEY_KP_2] = SDL_SCANCODE_KP_2,
        [PIC_KEY_KP_3] = SDL_SCANCODE_KP_3,
        [PIC_KEY_KP_0] = SDL_SCANCODE_KP_0,
        [PIC_KEY_KP_DOT] = SDL_SCANCODE_KP_DECIMAL,
        [PIC_KEY_F11] = SDL_SCANCODE_F11,
        [PIC_KEY_F12] = SDL_SCANCODE_F12,
        [PIC_KEY_KP_ENTER] = SDL_SCANCODE_KP_ENTER,
        [PIC_KEY_RCTRL] = SDL_SCANCODE_RCTRL,
        [PIC_KEY_KP_SLASH] = SDL_SCANCODE_KP_DIVIDE,
        [PIC_KEY_PRINTSCREEN] = SDL_SCANCODE_PRINTSCREEN,
        [PIC_KEY_RALT] = SDL_SCANCODE_RALT,
        [PIC_KEY_HOME] = SDL_SCANCODE_HOME,
        [PIC_KEY_UP] = SDL_SCANCODE_UP,
        [PIC_KEY_PAGEUP] = SDL_SCANCODE_PAGEUP,
        [PIC_KEY_LEFT] = SDL_SCANCODE_LEFT,
        [PIC_KEY_RIGHT] = SDL_SCANCODE_RIGHT,
        [PIC_KEY_END] = SDL_SCANCODE_END,
        [PIC_KEY_DOWN] = SDL_SCANCODE_DOWN,
        [PIC_KEY_PAGEDOWN] = SDL_SCANCODE_PAGEDOWN,
        [PIC_KEY_INSERT] = SDL_SCANCODE_INSERT,
        [PIC_KEY_DELETE] = SDL_SCANCODE_DELETE,
        [PIC_KEY_LWIN] = SDL_SCANCODE_LGUI,
        [PIC_KEY_RWIN] = SDL_SCANCODE_RGUI,
        [PIC_KEY_MENU] = SDL_SCANCODE_APPLICATION,
        [PIC_KEY_MEDIA_PREV] = SDL_SCANCODE_MEDIA_PREVIOUS_TRACK,
        [PIC_KEY_MEDIA_NEXT] = SDL_SCANCODE_MEDIA_NEXT_TRACK,
        [PIC_KEY_MEDIA_MUTE] = SDL_SCANCODE_MUTE,
        [PIC_KEY_MEDIA_PLAY] = SDL_SCANCODE_MEDIA_PLAY,
        [PIC_KEY_MEDIA_STOP] = SDL_SCANCODE_MEDIA_STOP,
        [PIC_KEY_VOLUME_DOWN] = SDL_SCANCODE_VOLUMEDOWN,
        [PIC_KEY_VOLUME_UP] = SDL_SCANCODE_VOLUMEUP,
        [PIC_KEY_WWW_HOME] = SDL_SCANCODE_AC_HOME,
    };
    _Static_assert(PIC_KEY_MAX == PIC_KEY_CODES_NUM, "Invalid SimpleOS keymap size");
    return (uint32_t)code < PIC_KEY_CODES_NUM ? keymap[(uint32_t)code] : SDL_SCANCODE_UNKNOWN;
}


static void SIMPLEOS_SendClose(SDL_Window *window, SDL_WindowData *data) {
    if (!data->close_sent) {
        data->close_sent = true;
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0);
    }
}
static void SIMPLEOS_HandleMessage(SDL_Window *window, const wm_server_message *message) {
    SDL_WindowData *data = window->internal;
    switch (message->type) {
        case wm_server_message_accepted:
            data->accepted = true;
            break;
        case wm_server_message_rejected:
            data->rejected = true;
            break;
        case wm_server_message_frame_done:
            data->frame_pending = false;
            break;
        case wm_server_message_key: {
            const SDL_Scancode scancode = SIMPLEOS_MapKey(message->key.code);
            if (scancode != SDL_SCANCODE_UNKNOWN) {
                SDL_SendKeyboardKey(0, SDL_DEFAULT_KEYBOARD_ID, (int)message->key.code, scancode, message->key.down);
            }
            if (message->key.down && message->key.key != '\0') {
                const char text[] = {message->key.key, '\0'};
                SDL_SendKeyboardText(text);
            }
            break;
        }
        case wm_server_message_visibility:
            SIMPLEOS_ApplyVisibility(window->id, message->visibility.visible);
            break;
        case wm_server_message_input_reset:
            SDL_ResetKeyboard();
            SIMPLEOS_ApplyVisibility(window->id, message->visibility.visible);
            break;
        case wm_server_message_close:
            data->accepted = false;
            data->disconnected = true;
            SIMPLEOS_SendClose(window, data);
            break;
        default:
            break;
    }
}

void SIMPLEOS_PumpEvents(SDL_VideoDevice *_this) {
    if (_this == nullptr || _this->internal == nullptr) {
        return;
    }
    const SDL_VideoData *video = _this->internal;
    SDL_Window *window = video->window;
    if (window == nullptr || window->internal == nullptr) {
        return;
    }

    SDL_WindowData *data = window->internal;
    while (!data->disconnected) {
        wm_server_message message;
        const int64_t size = state.api->file_read(data->responses_fd, sizeof(message), &message);
        if (size == file_error_would_block) {
            return;
        }
        if (size == 0) {
            data->accepted = false;
            data->disconnected = true;
            SIMPLEOS_SendClose(window, data);
            return;
        }
        if (size != sizeof(message)) {
            data->accepted = false;
            data->disconnected = true;
            SDL_SetError("Invalid response from SimpleOS window manager");
            SIMPLEOS_SendClose(window, data);
            return;
        }
        SIMPLEOS_HandleMessage(window, &message);
        if (SIMPLEOS_CurrentWindow(window->id) == nullptr) {
            return;
        }
    }
}


static SDL_Window *SIMPLEOS_CurrentWindow(const SDL_WindowID id) {
    SDL_Window *window = SDL_GetWindowFromID(id);
    return window != nullptr && window->internal != nullptr ? window : nullptr;
}
static void SIMPLEOS_ApplyVisibility(const SDL_WindowID id, const bool visible) {
    SDL_Window *window = SIMPLEOS_CurrentWindow(id);
    if (window == nullptr) {
        return;
    }
    SDL_WindowData *data = window->internal;
    if (data->visible == visible) {
        return;
    }

    data->visible = visible;
    SDL_SendWindowEvent(window, visible ? SDL_EVENT_WINDOW_EXPOSED : SDL_EVENT_WINDOW_OCCLUDED, 0, 0);
    window = SIMPLEOS_CurrentWindow(id);
    if (window != nullptr) {
        SDL_SetKeyboardFocus(visible ? window : nullptr);
    }
}
