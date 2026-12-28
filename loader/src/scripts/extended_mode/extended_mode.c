//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/printer.h"
#include "console/console.h"


void extended_mode_execute(const bool show_welcome) {
    if (show_welcome) {
        printer_printf("SimpleOS loader extended mode\n");
        printer_printf("See `help` for details\n");
    }
    printer_flush();
    console_execute();
}
