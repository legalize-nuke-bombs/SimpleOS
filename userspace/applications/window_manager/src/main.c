#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <bearssl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "client.h"


static const uint8_t PROTECTED_KEY[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
};


static SDL_Surface *load_encrypted_png(const char *path, const bool protected_file) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "failed to open file: %s\n", path);
        return NULL;
    }

    uint8_t *buf = NULL;
    SDL_Surface *surface = NULL;

    fseek(f, 0, SEEK_END);
    const int64_t fsize_raw = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fsize_raw <= 0) {
        fprintf(stderr, "invalid file size\n");
        goto cleanup;
    }

    const uint64_t fsize = (uint64_t)fsize_raw;
    buf = malloc(fsize);
    if (buf == NULL) {
        fprintf(stderr, "out of memory\n");
        goto cleanup;
    }

    if (fread(buf, 1, fsize, f) != fsize) {
        fprintf(stderr, "failed to read file\n");
        goto cleanup;
    }

    const uint8_t *png_data = buf;
    uint64_t png_size = fsize;

    if (protected_file) {
        if (fsize_raw < 28) {
            fprintf(stderr, "invalid encrypted file size\n");
            goto cleanup;
        }

        const uint8_t *iv = buf;
        uint8_t *ciphertext = buf + 12;
        const uint64_t data_len = fsize - 28;
        const uint8_t *file_tag = buf + 12 + data_len;
        uint8_t calc_tag[16];

        br_poly1305_ctmul_run(
            PROTECTED_KEY,
            iv,
            ciphertext,
            data_len,
            NULL,
            0,
            calc_tag,
            br_chacha20_ct_run,
            0
        );

        if (memcmp(file_tag, calc_tag, 16) != 0) {
            fprintf(stderr, "decryption failed: invalid tag\n");
            goto cleanup;
        }

        png_data = ciphertext;
        png_size = data_len;
    }

    SDL_IOStream *io = SDL_IOFromConstMem(png_data, png_size);
    if (io) {
        surface = SDL_LoadPNG_IO(io, true);
    }
    if (surface == NULL) {
        fprintf(stderr, "failed to decode png: %s\n", SDL_GetError());
    }

cleanup:
    free(buf);
    fclose(f);
    return surface;
}

static void present_surface(const uint64_t tab, const bool active, const uint32_t *surface_data) {
    if (active) {
        state.api->graphics_put_pixels(tab, surface_data);
    }
}
static void render_wallpaper(const uint64_t tab, const bool active, SDL_Surface *image, SDL_Surface *surface, const uint32_t *surface_data) {
    SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR);
    present_surface(tab, active, surface_data);
}
static void drop_client(client *connection, const uint64_t tab, const bool active, SDL_Surface *image, SDL_Surface *surface, const uint32_t *surface_data) {
    client_destroy(connection);
    render_wallpaper(tab, active, image, surface, surface_data);
}


int main(const int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <tab>\n", argv[0]);
        return 1;
    }

    char *end = NULL;
    const uint64_t tab = strtoull(argv[1], &end, 10);
    if (end == argv[1] || *end != '\0') {
        fprintf(stderr, "invalid tab: %s\n", argv[1]);
        return 1;
    }

    int32_t exit_code = 1;
    uint32_t *surface_data = NULL;
    SDL_Surface *surface = NULL;
    SDL_Surface *image = NULL;
    client connection;
    client_create(&connection);
    bool service_registered = false;

    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %llu\n", (unsigned long long)tab);
        return 1;
    }

    surface_data = malloc(state.api->graphics_size());
    if (surface_data == NULL) {
        goto done;
    }

    surface = SDL_CreateSurfaceFrom(
        (int32_t)state.api->graphics_width(),
        (int32_t)state.api->graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        surface_data,
        (int32_t)(state.api->graphics_pitch() * sizeof(uint32_t))
    );
    if (surface == NULL) {
        goto done;
    }

    image = load_encrypted_png("A:/wallpaper1.png", true);
    if (image == NULL) {
        goto done;
    }
    if (!state.api->service_reserve("wm")) {
        fprintf(stderr, "failed to reserve wm service\n");
        goto done;
    }
    service_registered = true;

    bool running = true;
    bool active = false;
    state.api->display_get_current_tab(&active, NULL);
    render_wallpaper(tab, active, image, surface, surface_data);

    while (running) {
        while (true) {
            event_reliable e;
            const int64_t size = state.api->file_read(FD_EVENT_RELIABLE, sizeof(e), &e);
            if (size < 0 || (size > 0 && size != sizeof(e))) {
                goto done;
            }
            if (size == 0) {
                break;
            }
            if (e.type == event_reliable_type_files_shared && !client_take_files(&connection, &e.files_shared)) {
                client_reject_files(&e.files_shared);
            }
        }

        while (true) {
            event_unreliable e;
            const int64_t size = state.api->file_read(FD_EVENT_UNRELIABLE, sizeof(e), &e);
            if (size < 0 || (size > 0 && size != sizeof(e))) {
                goto done;
            }
            if (size == 0) {
                break;
            }

            switch (e.type) {
                case event_unreliable_type_key:
                    if (e.key.code == PIC_KEY_Q && !connection.connected) {
                        running = false;
                    }
                    else if (connection.connected && !client_send_key(&connection, e.key)) {
                        drop_client(&connection, tab, active, image, surface, surface_data);
                    }
                    break;
                case event_unreliable_type_tab_switched:
                    active = e.tab_switched.visible;
                    present_surface(tab, active, surface_data);
                    if (connection.connected && !client_send_visibility(&connection, active)) {
                        drop_client(&connection, tab, active, image, surface, surface_data);
                    }
                    break;
                case event_unreliable_type_overflow:
                    state.api->display_get_current_tab(&active, NULL);
                    present_surface(tab, active, surface_data);
                    if (connection.connected && !client_send_input_reset(&connection, active)) {
                        drop_client(&connection, tab, active, image, surface, surface_data);
                    }
                    break;
                default:
                    break;
            }
        }

        if (connection.pid && !client_alive(&connection)) {
            drop_client(&connection, tab, active, image, surface, surface_data);
        }
        while (connection.pid) {
            const client_event kind = client_next(&connection);
            if (kind == client_event_none) {
                break;
            }
            if (kind == client_event_disconnected || kind == client_event_error) {
                drop_client(&connection, tab, active, image, surface, surface_data);
                break;
            }
            if (kind == client_event_frame) {
                memcpy(surface_data, connection.pixels, state.api->graphics_size());
                present_surface(tab, active, surface_data);
                if (!client_frame_done(&connection)) {
                    drop_client(&connection, tab, active, image, surface, surface_data);
                    break;
                }
            }
        }
    }

    exit_code = 0;

done:
    if (connection.pid) {
        if (client_alive(&connection)) {
            client_send_close(&connection);
        }
        client_destroy(&connection);
    }
    if (service_registered) {
        state.api->service_release();
    }
    if (image) SDL_DestroySurface(image);
    if (surface) SDL_DestroySurface(surface);
    free(surface_data);
    state.api->display_release_tab(tab);
    return exit_code;
}
