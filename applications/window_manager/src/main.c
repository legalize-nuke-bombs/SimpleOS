//
// Created by nikita on 21.12.2026.
//

#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;


int main() {
    if (!state.api->display_book_tab(state.pid, TAB)) {
        return 1;
    }

    uint32_t *surface_data = malloc(state.api->graphics_size());
    if (surface_data == NULL) {
        state.api->display_release_tab(state.pid, TAB);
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
        state.api->display_release_tab(state.pid, TAB);
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL) {
        SDL_DestroySurface(surface);
        free(surface_data);
        state.api->display_release_tab(state.pid, TAB);
        return 1;
    }

    SDL_Surface *image = SDL_LoadPNG("A:/wallpaper1.png");
    if (image == NULL) {
        state.api->console_print(state.pid, TAB, SDL_GetError(), 0xFFFFFFFF);
        state.api->console_flush(state.pid, TAB);
        SDL_DestroyRenderer(renderer);
        SDL_DestroySurface(surface);
        free(surface_data);
        state.api->display_release_tab(state.pid, TAB);
        return 1;
    }

    int result = 0;
    while (true) {
        SDL_RenderClear(renderer);
        SDL_FlushRenderer(renderer);
        if (SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR)) {
            state.api->graphics_put_pixels(state.pid, TAB, surface_data);
        }
        else {
            state.api->console_print(state.pid, TAB, SDL_GetError(), 0xFFFFFFFF);
            state.api->console_flush(state.pid, TAB);
            result = 1;
            break;
        }
    }


    SDL_DestroySurface(image);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    free(surface_data);
    state.api->display_release_tab(state.pid, TAB);
    return result;
}
