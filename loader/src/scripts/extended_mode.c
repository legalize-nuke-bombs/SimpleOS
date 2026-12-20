//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/printer.h"
#include "console.h"


static struct {

} extended_mode;


void extended_mode_create() {
    printer_println("SimpleOS loader extended mode");
    printer_flush();
    console_create();
}
