#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include <bearssl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>


static const uint8_t PROTECTED_KEY[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
};


static SDL_Surface *load_encrypted_png(const char *path, const bool protected_file) {
    FILE *f = fopen(path, "rb");
    if (!f) {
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
    if (!buf) {
        fprintf(stderr, "out of memory\n");
        goto cleanup;
    }

    if (fread(buf, 1, fsize, f) != fsize) {
        fprintf(stderr, "failed to read file: %s\n", path);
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
    if (!surface) {
        fprintf(stderr, "failed to decode png: %s\n", SDL_GetError());
    }

cleanup:
    free(buf);
    fclose(f);
    return surface;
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
    SDL_Renderer *renderer = NULL;
    SDL_Surface *image = NULL;

    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %llu\n", (unsigned long long)tab);
        return 1;
    }

    surface_data = malloc(state.api->graphics_size());
    if (!surface_data) {
        goto done;
    }

    surface = SDL_CreateSurfaceFrom(
        (int32_t)state.api->graphics_width(),
        (int32_t)state.api->graphics_height(),
        SDL_PIXELFORMAT_XRGB8888,
        surface_data,
        (int32_t)(state.api->graphics_pitch() * sizeof(uint32_t))
    );
    if (!surface) {
        goto done;
    }

    renderer = SDL_CreateSoftwareRenderer(surface);
    if (!renderer) {
        goto done;
    }

    image = load_encrypted_png("A:/wallpaper1.png", true);
    if (!image) {
        goto done;
    }

    bool running = true;
    bool active = false;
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
                default:
                    break;
            }
        }

        if (active) {
            SDL_RenderClear(renderer);
            SDL_FlushRenderer(renderer);
            SDL_BlitSurfaceScaled(image, NULL, surface, NULL, SDL_SCALEMODE_LINEAR);
            state.api->graphics_put_pixels(tab, surface_data);
        }
    }

    exit_code = 0;

done:
    if (image) SDL_DestroySurface(image);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (surface) SDL_DestroySurface(surface);
    free(surface_data);
    state.api->display_release_tab(tab);
    return exit_code;
}
