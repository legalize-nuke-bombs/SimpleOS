//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/printer.h"
#include "shared/cpu.h"


void extended_mode_start() {
    printer_println("SimpleOS loader extended mode");
    printer_print(">");
    printer_flush();
    cpu_hard_hlt();
}
