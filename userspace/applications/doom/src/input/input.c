#include "input.h"
#include <SDL3/SDL.h>
#include "../../upstream/doomgeneric/doomkeys.h"


static unsigned char map_key(const SDL_KeyboardEvent *event);


int input_get_key(int *pressed, unsigned char *key, bool *quit) {
    *quit = false;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            *quit = true;
            return 0;
        }
        if ((event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) && !event.key.repeat) {
            const unsigned char doom_key = map_key(&event.key);
            if (doom_key != 0) {
                *pressed = event.type == SDL_EVENT_KEY_DOWN ? 1 : 0;
                *key = doom_key;
                return 1;
            }
        }
    }
    return 0;
}


static unsigned char map_key(const SDL_KeyboardEvent *event) {
    switch (event->scancode) {
        case SDL_SCANCODE_ESCAPE:     return KEY_ESCAPE;
        case SDL_SCANCODE_BACKSPACE:  return KEY_BACKSPACE;
        case SDL_SCANCODE_TAB:        return KEY_TAB;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER:   return KEY_ENTER;
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL:      return KEY_FIRE;
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT:     return KEY_RSHIFT;
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT:       return KEY_RALT;
        case SDL_SCANCODE_SPACE:      return KEY_USE;
        case SDL_SCANCODE_UP:         return KEY_UPARROW;
        case SDL_SCANCODE_DOWN:       return KEY_DOWNARROW;
        case SDL_SCANCODE_LEFT:       return KEY_LEFTARROW;
        case SDL_SCANCODE_RIGHT:      return KEY_RIGHTARROW;
        case SDL_SCANCODE_EQUALS:     return KEY_EQUALS;
        case SDL_SCANCODE_MINUS:      return KEY_MINUS;
        case SDL_SCANCODE_F1:         return KEY_F1;
        case SDL_SCANCODE_F2:         return KEY_F2;
        case SDL_SCANCODE_F3:         return KEY_F3;
        case SDL_SCANCODE_F4:         return KEY_F4;
        case SDL_SCANCODE_F5:         return KEY_F5;
        case SDL_SCANCODE_F6:         return KEY_F6;
        case SDL_SCANCODE_F7:         return KEY_F7;
        case SDL_SCANCODE_F8:         return KEY_F8;
        case SDL_SCANCODE_F9:         return KEY_F9;
        case SDL_SCANCODE_F10:        return KEY_F10;
        case SDL_SCANCODE_F11:        return KEY_F11;
        case SDL_SCANCODE_F12:        return KEY_F12;
        default:
            if (event->key >= 'A' && event->key <= 'Z') {
                return (unsigned char)(event->key + 32);
            }
            if (event->key >= 32 && event->key <= 126) {
                return (unsigned char)event->key;
            }
            return 0;
    }
}
