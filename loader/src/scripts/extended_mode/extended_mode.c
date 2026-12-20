//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/printer.h"
#include "console/console.h"


void extended_mode_execute() {
    printer_println("SimpleOS loader extended mode");
    printer_flush();
    console_execute();
}
