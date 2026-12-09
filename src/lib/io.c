//
// Created by nikita on 09.12.2026.
//

#include "io.h"

void outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}