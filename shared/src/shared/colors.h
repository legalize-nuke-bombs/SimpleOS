//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_SHARED_COLORS_H
#define SIMPLEOS_SHARED_COLORS_H

#include "types.h"

extern const uint32_t color_black32;
extern const uint32_t color_white32;
extern const uint32_t color_red32;
extern const uint32_t color_green32;
extern const uint32_t color_blue32;
extern const uint32_t color_yellow32;
extern const uint32_t color_cyan32;
extern const uint32_t color_magenta32;
extern const uint32_t color_gray32;


extern const uint8_t color_black8;
extern const uint8_t color_white8;
extern const uint8_t color_red8;
extern const uint8_t color_green8;
extern const uint8_t color_blue8;
extern const uint8_t color_yellow8;
extern const uint8_t color_cyan8;
extern const uint8_t color_magenta8;
extern const uint8_t color_gray8;


uint32_t color32_from_color8(uint8_t color8);
uint8_t color8_from_color32(uint32_t color32);

#endif //SIMPLEOS_SHARED_COLORS_H
