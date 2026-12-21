//
// Created by nikita on 21.12.2026.
//

#include <SDL3/SDL.h>
#include <simpleos/runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;


int main() {
    if (!simpleos_display_book_tab(TAB)) {
        return 1;
    }

    uint32_t *surface_data = malloc(simpleos_graphics_size());
    if (surface_data == NULL) {
        simpleos_display_release_tab(TAB);
        return 1;
    }
    SDL_Surface *surface = SDL_CreateSurfaceFrom(
        (int)simpleos_graphics_width(),
        (int)simpleos_graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        surface_data,
        (int)(simpleos_graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == NULL) {
        free(surface_data);
        simpleos_display_release_tab(TAB);
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL) {
        SDL_DestroySurface(surface);
        free(surface_data);
        simpleos_display_release_tab(TAB);
        return 1;
    }

    SDL_SetRenderDrawColor(renderer, 24, 28, 40, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 180, 80, 120, 255);
    const SDL_FRect rect = { .x = 40.0f, .y = 40.0f, .w = 240.0f, .h = 140.0f };
    SDL_RenderFillRect(renderer, &rect);
    SDL_FlushRenderer(renderer);
    simpleos_graphics_put_pixels(TAB, surface_data);

    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    free(surface_data);
    simpleos_display_release_tab(TAB);
    return 0;
}
