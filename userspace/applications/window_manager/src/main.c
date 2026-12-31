#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "client.h"
#include "wallpaper.h"


static bool parse_tab(const char *text, uint64_t *output);
static void present(uint64_t tab, const uint32_t *pixels);
static void render_wallpaper(uint64_t tab, SDL_Surface *image, SDL_Surface *surface, const uint32_t *pixels);
static void drop_client(client *connection, uint64_t tab, SDL_Surface *image, SDL_Surface *surface, const uint32_t *pixels);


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
    uint32_t *pixels = nullptr;
    SDL_Surface *surface = nullptr;
    SDL_Surface *image = nullptr;
    client connection;
    client_create(&connection);
    bool service_registered = false;

    if (!state.api->service_reserve("wm")) {
        goto done;
    }
    service_registered = true;
    pixels = malloc(state.api->graphics_size());
    if (pixels == nullptr) {
        goto done;
    }
    surface = SDL_CreateSurfaceFrom(
        (int32_t)state.api->graphics_width(),
        (int32_t)state.api->graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        pixels,
        (int32_t)(state.api->graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == nullptr) {
        goto done;
    }
    image = wallpaper_load("A:/wallpaper1.png");
    if (image == nullptr) {
        goto done;
    }
    if (!SDL_BlitSurfaceScaled(image, nullptr, surface, nullptr, SDL_SCALEMODE_LINEAR)) {
        goto done;
    }
    present(tab, pixels);

    bool running = true;
    while (running) {
        while (true) {
            file_offer_inbox_entry entry;
            const file_share_result result = state.api->file_share_next(&entry);
            if (result == file_share_empty) {
                break;
            }
            if (result != file_share_received) {
                goto done;
            }
            if (connection.pid || !client_take_files(&connection, &entry)) {
                client_reject_files(&entry);
            }
        }

        input_event event;
        while (state.api->input_read(&event)) {
            switch (event.type) {
                case input_event_type_key:
                    if (event.key.down && event.key.code == PIC_KEY_Q && !connection.connected) {
                        running = false;
                    }
                    else if (connection.connected && !client_send_key(&connection, event.key)) {
                        drop_client(&connection, tab, image, surface, pixels);
                    }
                    break;
                case input_event_type_visibility:
                    present(tab, pixels);
                    if (connection.connected && !client_send_visibility(&connection, event.visibility.visible)) {
                        drop_client(&connection, tab, image, surface, pixels);
                    }
                    break;
                case input_event_type_overflow:
                    present(tab, pixels);
                    if (connection.connected) {
                        bool visible;
                        state.api->display_get_current_tab(&visible, nullptr);
                        if (!client_send_input_reset(&connection, visible)) {
                            drop_client(&connection, tab, image, surface, pixels);
                        }
                    }
                    break;
                default:
                    break;
            }
        }

        while (connection.pid) {
            const client_event event_kind = client_next(&connection);
            if (event_kind == client_event_none) {
                break;
            }
            if (event_kind == client_event_disconnected || event_kind == client_event_error) {
                drop_client(&connection, tab, image, surface, pixels);
                break;
            }
            if (event_kind == client_event_frame) {
                memcpy(pixels, connection.pixels, state.api->graphics_size());
                present(tab, pixels);
                if (!client_frame_done(&connection)) {
                    drop_client(&connection, tab, image, surface, pixels);
                    break;
                }
            }
        }
        SDL_Delay(1);
    }
    exit_code = 0;

done:
    if (connection.pid) {
        client_send_close(&connection);
        client_destroy(&connection);
    }
    if (service_registered) {
        state.api->service_release();
    }
    if (image) {
        SDL_DestroySurface(image);
    }
    if (surface) {
        SDL_DestroySurface(surface);
    }
    free(pixels);
    state.api->display_release_tab(tab);
    return exit_code;
}


static bool parse_tab(const char *text, uint64_t *output) {
    if (text == nullptr || output == nullptr) {
        return false;
    }
    errno = 0;
    char *end = nullptr;
    const uint64_t tab = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || tab >= DISPLAY_MODULE_TABS_NUM || tab == DISPLAY_MODULE_KERNEL_TAB) {
        return false;
    }
    *output = tab;
    return true;
}
static void present(const uint64_t tab, const uint32_t *pixels) {
    bool active = false;
    uint64_t current_tab = UINT64_MAX;
    state.api->display_get_current_tab(&active, &current_tab);
    if (active && current_tab == tab) {
        state.api->graphics_put_pixels(tab, pixels, state.api->graphics_size());
    }
}
static void render_wallpaper(const uint64_t tab, SDL_Surface *image, SDL_Surface *surface, const uint32_t *pixels) {
    SDL_BlitSurfaceScaled(image, nullptr, surface, nullptr, SDL_SCALEMODE_LINEAR);
    present(tab, pixels);
}
static void drop_client(client *connection, const uint64_t tab, SDL_Surface *image, SDL_Surface *surface, const uint32_t *pixels) {
    client_destroy(connection);
    render_wallpaper(tab, image, surface, pixels);
}
