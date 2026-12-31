#include "wallpaper.h"
#include <bearssl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>


#define WALLPAPER_NONCE_SIZE 12
#define WALLPAPER_TAG_SIZE 16
#define WALLPAPER_OVERHEAD (WALLPAPER_NONCE_SIZE + WALLPAPER_TAG_SIZE)


static const uint8_t PROTECTED_KEY[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
};


SDL_Surface* wallpaper_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == nullptr) {
        fprintf(stderr, "failed to open file: %s\n", path);
        return nullptr;
    }

    uint8_t *buf = nullptr;
    SDL_Surface *surface = nullptr;
    if (fseek(f, 0, SEEK_END) != 0) {
        fprintf(stderr, "failed to seek file: %s\n", path);
        goto cleanup;
    }
    const int64_t fsize_raw = ftell(f);
    if (fsize_raw <= WALLPAPER_OVERHEAD) {
        fprintf(stderr, "invalid encrypted file size\n");
        goto cleanup;
    }
    if (fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "failed to rewind file: %s\n", path);
        goto cleanup;
    }

    const uint64_t fsize = (uint64_t)fsize_raw;
    buf = malloc(fsize);
    if (buf == nullptr) {
        fprintf(stderr, "out of memory\n");
        goto cleanup;
    }
    if (fread(buf, 1, fsize, f) != fsize) {
        fprintf(stderr, "failed to read file\n");
        goto cleanup;
    }

    const uint8_t *nonce = buf;
    uint8_t *png_data = buf + WALLPAPER_NONCE_SIZE;
    const uint64_t png_size = fsize - WALLPAPER_OVERHEAD;
    const uint8_t *file_tag = png_data + png_size;
    uint8_t calculated_tag[WALLPAPER_TAG_SIZE];
    br_poly1305_ctmul_run(
        PROTECTED_KEY,
        nonce,
        png_data,
        png_size,
        nullptr,
        0,
        calculated_tag,
        br_chacha20_ct_run,
        0
    );

    uint8_t different = 0;
    for (uint64_t i = 0; i < WALLPAPER_TAG_SIZE; i++) {
        different |= file_tag[i] ^ calculated_tag[i];
    }
    if (different) {
        fprintf(stderr, "decryption failed: invalid tag\n");
        goto cleanup;
    }

    SDL_IOStream *io = SDL_IOFromConstMem(png_data, png_size);
    if (io == nullptr) {
        fprintf(stderr, "failed to create png input: %s\n", SDL_GetError());
        goto cleanup;
    }
    surface = SDL_LoadPNG_IO(io, true);
    if (surface == nullptr) {
        fprintf(stderr, "failed to decode png: %s\n", SDL_GetError());
    }

cleanup:
    free(buf);
    fclose(f);
    return surface;
}
