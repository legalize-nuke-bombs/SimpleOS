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

    uint32_t *bb = malloc(simpleos_graphics_size());
    if (bb == NULL) {
        simpleos_display_release_tab(TAB);
        return 1;
    }

    SDL_Surface *surface = SDL_CreateSurfaceFrom(
        (int)simpleos_graphics_width(),
        (int)simpleos_graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        bb,
        (int)(simpleos_graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == NULL) {
        free(bb);
        simpleos_display_release_tab(TAB);
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL) {
        SDL_DestroySurface(surface);
        free(bb);
        simpleos_display_release_tab(TAB);
        return 1;
    }

    bool result = SDL_SetRenderDrawColor(renderer, 24, 28, 40, 255);
    result = SDL_RenderClear(renderer) && result;
    result = SDL_SetRenderDrawColor(renderer, 180, 80, 120, 255) && result;
    const SDL_FRect rect = { 40.0f, 40.0f, 240.0f, 140.0f };
    result = SDL_RenderFillRect(renderer, &rect) && result;
    result = SDL_FlushRenderer(renderer) && result;
    result = simpleos_graphics_put_pixels(TAB, bb) && result;

    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    free(bb);
    simpleos_display_release_tab(TAB);
    return result ? 0 : 1;
}
