#ifndef SIMPLEOS_LOADER_BOOT_INFO_FRAMEBUFFER_H
#define SIMPLEOS_LOADER_BOOT_INFO_FRAMEBUFFER_H

#include <shared/types.h>

typedef struct {
    uint64_t address;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} boot_framebuffer;

#endif
