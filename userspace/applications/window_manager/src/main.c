#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "wallpaper.h"


static bool parse_tab(const char *text, uint64_t *output);
static void present(uint64_t tab, uint32_t *pixels);


int main(const int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <tab>\n", argv[0]);
        return 1;
    }

    uint64_t tab;
    if (!parse_tab(argv[1], &tab)) {
        fprintf(stderr, "invalid tab: %s\n", argv[1]);
        return 1;
    }
    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %" PRIu64 "\n", tab);
        return 1;
    }

    int32_t exit_code = 1;
    uint32_t *surface_data = NULL;
    SDL_Surface *surface = NULL;
    SDL_Surface *image = NULL;
    const uint32_t width = state.api->graphics_width();
    const uint32_t height = state.api->graphics_height();
    const uint64_t pitch = state.api->graphics_pitch();
    const uint64_t pitch_bytes = pitch * sizeof(uint32_t);
    if (width == 0 || height == 0 || width > INT32_MAX || height > INT32_MAX ||
        pitch == 0 || pitch_bytes > INT32_MAX || state.api->graphics_size() != pitch_bytes * height) {
        fprintf(stderr, "invalid display geometry\n");
        goto done;
    }

    surface_data = malloc(state.api->graphics_size());
    if (surface_data == NULL) {
        fprintf(stderr, "failed to allocate display framebuffer\n");
        goto done;
    }
    surface = SDL_CreateSurfaceFrom((int32_t)width, (int32_t)height, SDL_PIXELFORMAT_XRGB8888, surface_data, (int32_t)pitch_bytes);
    if (surface == NULL) {
        fprintf(stderr, "failed to create display surface: %s\n", SDL_GetError());
        goto done;
    }

    image = wallpaper_load("A:/wallpaper1.png");
    if (image == NULL) {
        goto done;
    }
    if (!SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR)) {
        fprintf(stderr, "failed to scale wallpaper: %s\n", SDL_GetError());
        goto done;
    }
    SDL_DestroySurface(image);
    image = NULL;
    SDL_DestroySurface(surface);
    surface = NULL;

    present(tab, surface_data);
    bool running = true;
    while (running) {
        input_event event;
        while (running && state.api->input_read(&event)) {
            switch (event.type) {
                case input_event_type_key:
                    if (event.key.down && event.key.code == PIC_KEY_Q) {
                        running = false;
                    }
                    break;
                case input_event_type_visibility:
                    if (event.visibility.visible) {
                        present(tab, surface_data);
                    }
                    break;
                case input_event_type_overflow:
                    present(tab, surface_data);
                    break;
                default:
                    break;
            }
        }
        if (running) {
            SDL_Delay(16);
        }
    }
    exit_code = 0;

done:
    if (image) {
        SDL_DestroySurface(image);
    }
    if (surface) {
        SDL_DestroySurface(surface);
    }
    free(surface_data);
    state.api->display_release_tab(tab);
    return exit_code;
}


static bool parse_tab(const char *text, uint64_t *output) {
    if (text == NULL || *text == '\0') {
        return false;
    }
    for (const char *cursor = text; *cursor; cursor++) {
        if (*cursor < '0' || *cursor > '9') {
            return false;
        }
    }

    errno = 0;
    char *end = NULL;
    const uint64_t tab = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || tab >= DISPLAY_MODULE_TABS_NUM || tab == DISPLAY_MODULE_KERNEL_TAB) {
        return false;
    }
    *output = tab;
    return true;
}
static void present(const uint64_t tab, uint32_t *pixels) {
    bool active = false;
    uint64_t current_tab = UINT64_MAX;
    state.api->display_get_current_tab(&active, &current_tab);
    if (active && current_tab == tab) {
        state.api->graphics_put_pixels(tab, pixels, state.api->graphics_size());
    }
}
