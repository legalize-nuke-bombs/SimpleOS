#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <simple_runtime.h>
#include "doomgeneric/doomgeneric.h"
#include "doomgeneric/doomkeys.h"
#include "doomgeneric/i_system.h"


static SDL_Window *window;
static SDL_Surface *window_surface;
static SDL_Surface *doom_surface;
static bool running;
static uint64_t ns_start;


static void shutdown_sdl() {
    if (doom_surface != NULL) {
        SDL_DestroySurface(doom_surface);
        doom_surface = NULL;
    }
    window_surface = NULL;
    if (window != NULL) {
        SDL_DestroyWindow(window);
        window = NULL;
    }
    SDL_Quit();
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
            if (event->key >= 'A' && event->key <= 'Z') return (unsigned char)(event->key + 32);
            if (event->key >= 32 && event->key <= 126) return (unsigned char)event->key;
            return 0;
    }
}


void DG_Init() {
    I_AtExit(shutdown_sdl, true);
    doom_surface = SDL_CreateSurfaceFrom(
        DOOMGENERIC_RESX,
        DOOMGENERIC_RESY,
        SDL_PIXELFORMAT_XRGB8888,
        DG_ScreenBuffer,
        DOOMGENERIC_RESX * sizeof(uint32_t)
    );
    if (doom_surface == NULL) {
        I_Error("SDL_CreateSurfaceFrom failed: %s", SDL_GetError());
    }
}
void DG_DrawFrame() {
    if (!SDL_BlitSurfaceScaled(doom_surface, NULL, window_surface, NULL, SDL_SCALEMODE_NEAREST)) {
        fprintf(stderr, "SDL_BlitSurfaceScaled failed: %s\n", SDL_GetError());
        running = false;
        return;
    }
    if (!SDL_UpdateWindowSurface(window)) {
        fprintf(stderr, "SDL_UpdateWindowSurface failed: %s\n", SDL_GetError());
        running = false;
    }
}
void DG_SleepMs(const uint32_t ms) {
    const uint64_t ns = 1000000ULL * ms;
    uint64_t start;
    state.api->clock_get_ns(&start);
    while (true) {
        uint64_t current;
        state.api->clock_get_ns(&current);
        if (current - start >= ns) {
            break;
        }
    }
}
uint32_t DG_GetTicksMs() {
    uint64_t current;
    state.api->clock_get_ns(&current);
    return (current - ns_start) / 1000000;
}
int DG_GetKey(int *pressed, unsigned char *key) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            running = false;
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
void DG_SetWindowTitle(const char *title) {
    if (window != NULL) {
        SDL_SetWindowTitle(window, title);
    }
}


int main(const int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <wad_filename> <tab>\n", argv[0]);
        return 1;
    }
    char *end = NULL;
    const uint64_t tab = strtoull(argv[2], &end, 10);
    if (end == argv[2] || *end != '\0') {
        fprintf(stderr, "invalid tab: %s\n", argv[2]);
        return 1;
    }
    state.display_tab = tab;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    window = SDL_CreateWindow("DOOM", (int)state.api->graphics_width(), (int)state.api->graphics_height(), SDL_WINDOW_FULLSCREEN);
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        shutdown_sdl();
        return 1;
    }
    window_surface = SDL_GetWindowSurface(window);
    if (window_surface == NULL) {
        fprintf(stderr, "SDL_GetWindowSurface failed: %s\n", SDL_GetError());
        shutdown_sdl();
        return 1;
    }

    running = true;
    state.api->clock_get_ns(&ns_start);
    char *doom_argv[] = {argv[0], "-iwad", argv[1], NULL};
    doomgeneric_Create(3, doom_argv);
    while (running) {
        doomgeneric_Tick();
    }

    shutdown_sdl();
    return 0;
}
