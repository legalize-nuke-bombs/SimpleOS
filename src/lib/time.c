//
// Created by nikita on 08.12.2026.
//

#include "time.h"


void time_hard_sleep() {
    while (true) {
        __asm__ volatile ("cli; hlt");
    }
}