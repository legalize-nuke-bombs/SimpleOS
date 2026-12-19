//
// Created by nikita on 20.12.2026.
//

#include "engine.h"
#include "modules/printer.h"


void engine_create(const efi_context *efi_context) {
    printer_create(efi_context);
}

void engine_start() {
    printer_print(u"Hello from SimpleOS bootloader\n");
}