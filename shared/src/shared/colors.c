//
// Created by nikita on 08.12.2026.
//

#include "shared/colors.h"


const uint32_t color_black32 = 0x00000000;
const uint32_t color_white32 = 0xFFFFFFFF;
const uint32_t color_red32 = 0x00FF0000;
const uint32_t color_green32 = 0x0000FF00;
const uint32_t color_blue32 = 0x000000FF;
const uint32_t color_yellow32 = 0x00FFFF00;
const uint32_t color_cyan32 = 0x0000FFFF;
const uint32_t color_magenta32 = 0x00FF00FF;
const uint32_t color_gray32    = 0x00808080;


#define COLOR8_FROM_32(c32) ((uint8_t)( \
    (((uint32_t)(c32) >> 16) & 0xE0) |  \
    (((uint32_t)(c32) >> 11) & 0x1C) |  \
    (((uint32_t)(c32) >> 6)  & 0x03)    \
))
#define COLOR32_FROM_8(c8) ( \
    ((uint32_t)((((c8) & 0xE0) | (((c8) & 0xE0) >> 3) | (((c8) & 0xE0) >> 6)) & 0xFF) << 16) | \
    ((uint32_t)((((c8) & 0x1C) << 3) | ((c8) & 0x1C) | (((c8) & 0x1C) >> 3)) << 8)            | \
    ((uint32_t)(((c8) & 0x03) * 85))                                                           \
)



const uint8_t color_black8     = COLOR8_FROM_32(color_black32);
const uint8_t color_white8     = COLOR8_FROM_32(color_white32);
const uint8_t color_red8       = COLOR8_FROM_32(color_red32);
const uint8_t color_green8     = COLOR8_FROM_32(color_green32);
const uint8_t color_blue8      = COLOR8_FROM_32(color_blue32);
const uint8_t color_yellow8    = COLOR8_FROM_32(color_yellow32);
const uint8_t color_cyan8      = COLOR8_FROM_32(color_cyan32);
const uint8_t color_magenta8   = COLOR8_FROM_32(color_magenta32);
const uint8_t color_gray8      = COLOR8_FROM_32(color_gray32);


uint8_t color8_from_color32(const uint32_t color32) {
    return COLOR8_FROM_32(color32);
}
uint32_t color32_from_color8(const uint8_t color8) {
    return COLOR32_FROM_8(color8);
}