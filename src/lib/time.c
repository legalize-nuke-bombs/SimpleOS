//
// Created by nikita on 08.12.2026.
//

#include "time.h"


void time_sleep_forever() {
    while (1) {
        __asm__ volatile ("cli; hlt");
    }
}