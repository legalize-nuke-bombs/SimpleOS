//
// Created by nikita on 21.12.2026.
//

#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;


int main() {
    if (!state.api->display_book_tab(TAB)) {
        return 1;
    }

    uint32_t *surface_data = malloc(state.api->graphics_size());
    if (surface_data == NULL) {
        state.api->display_release_tab(TAB);
        return 1;
    }
    SDL_Surface *surface = SDL_CreateSurfaceFrom(
        (int)state.api->graphics_width(),
        (int)state.api->graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        surface_data,
        (int)(state.api->graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == NULL) {
        free(surface_data);
        state.api->display_release_tab(TAB);
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL) {
        SDL_DestroySurface(surface);
        free(surface_data);
        state.api->display_release_tab(TAB);
        return 1;
    }

    SDL_Surface *image = SDL_LoadPNG("A:/wallpaper1.png");
    if (image == NULL) {
        state.api->console_print(TAB, SDL_GetError(), 0xFFFFFFFF);
        state.api->console_flush(TAB);
        SDL_DestroyRenderer(renderer);
        SDL_DestroySurface(surface);
        free(surface_data);
        state.api->display_release_tab(TAB);
        return 1;
    }

    bool running = true;
    while (running) {
        event e;
        while (state.api->event_queue_pop(&e)) {
            switch (e.type) {
                case event_type_key: {
                    if (e.key.code == KEY_Q) {
                        running = false;
                    }
                }
            }
        }
        SDL_RenderClear(renderer);
        SDL_FlushRenderer(renderer);
        if (SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR)) {
            state.api->graphics_put_pixels(TAB, surface_data);
        }
        else {
            state.api->console_print(TAB, SDL_GetError(), 0xFFFFFFFF);
            state.api->console_flush(TAB);
            break;
        }
    }

    SDL_DestroySurface(image);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    free(surface_data);
    state.api->display_release_tab(TAB);
    return 0;
}
