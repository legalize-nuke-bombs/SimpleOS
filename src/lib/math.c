//
// Created by nikita on 07.12.2026.
//

#include "math.h"

uint64_t minu64(const uint64_t a, const uint64_t b) {
    return a < b ? a : b;
}
uint64_t maxu64(const uint64_t a, const uint64_t b) {
    return a > b ? a : b;
}

uint32_t maxu32(const uint32_t a, const uint32_t b) {
    return a > b ? a : b;
}
uint32_t minu32(const uint32_t a, const uint32_t b) {
    return a < b ? a : b;
}