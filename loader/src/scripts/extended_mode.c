//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/printer.h"
#include "shared/cpu.h"


void extended_mode_start() {
    printer_print(u"SimpleOS loader extended mode\r\n");
    cpu_hard_hlt();
}
