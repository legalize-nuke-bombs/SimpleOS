#pragma once

#include <shared/types.h>
#include "../pixel_format.h"


typedef struct {
    uint64_t framebuffer_size;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t version;
    pixel_format format;
} client_message_connect;
