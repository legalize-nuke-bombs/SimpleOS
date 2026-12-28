#pragma once

#include <shared/types.h>

typedef struct {
    uint64_t address;
    uint32_t width;
    uint32_t height;
    uint32_t pixels_per_scan_line;
} boot_framebuffer;
