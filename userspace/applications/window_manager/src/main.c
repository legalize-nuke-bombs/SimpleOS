//
// Created by nikita on 21.12.2026.
//

#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;


int main() {
    // TODO добавить чтение вкладки из аргумента по аналогии с vterminal

    uint32_t *surface_data = NULL;
    SDL_Surface *surface = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Surface *image = NULL;

    if (!state.api->display_book_tab(TAB)) {
        goto done;
    }

    surface_data = malloc(state.api->graphics_size());
    if (surface_data == NULL) {
        goto done;
    }
    surface = SDL_CreateSurfaceFrom(
        (int)state.api->graphics_width(),
        (int)state.api->graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        surface_data,
        (int)(state.api->graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == NULL) {
        goto done;
    }

    renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL) {
        goto done;
    }

    image = SDL_LoadPNG("A:/wallpaper1.png");
    if (image == NULL) {
        goto done;
    }

    bool running = true;
    bool active;
    state.api->display_get_current_tab(&active, NULL);

    while (running) {
        event e;
        while (state.api->event_queue_pop(&e)) {
            switch (e.type) {
                case event_type_key: {
                    if (e.key.code == KEY_Q) {
                        running = false;
                    }
                    break;
                }
                case event_type_tab_switched: {
                    active = e.tab_switched.new_tab_visible;
                    break;
                }
            }
        }

        if (active) {
            SDL_RenderClear(renderer);
            SDL_FlushRenderer(renderer);
            SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR);
            state.api->graphics_put_pixels(TAB, surface_data);
        }
    }

done:
    if (image) SDL_DestroySurface(image);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (surface) SDL_DestroySurface(surface);
    if (surface_data) free(surface_data);
    state.api->display_release_tab(TAB);
    return 0;
}
