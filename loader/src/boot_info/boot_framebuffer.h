#pragma once

#include <shared/types.h>

typedef struct {
    uint64_t address;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} boot_framebuffer;
