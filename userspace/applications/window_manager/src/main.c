//
// Created by nikita on 21.12.2026.
//

#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <stdlib.h>


int main(const int argc, char** argv) {
    if (argc < 1 || argv[0] == NULL) {
        return 1;
    }

    char* end = NULL;
    const uint64_t tab = strtoull(argv[0], &end, 10);
    if (end == argv[0] || *end != '\0') {
        return 1;
    }

    uint32_t *surface_data = NULL;
    SDL_Surface *surface = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Surface *image = NULL;

    if (!state.api->display_book_tab(tab)) {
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
        for (;;) {
            const int64_t size = state.api->file_read(FD_EVENT, sizeof(e), &e);
            if (size < 0 || (size > 0 && size != sizeof(e))) {
                goto done;
            }
            if (size == 0) {
                break;
            }
            switch (e.type) {
                case event_type_key: {
                    if (e.key.code == PIC_KEY_Q) {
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
            state.api->graphics_put_pixels(tab, surface_data);
        }
    }

done:
    if (image) SDL_DestroySurface(image);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (surface) SDL_DestroySurface(surface);
    if (surface_data) free(surface_data);
    state.api->display_release_tab(tab);
    return 0;
}
