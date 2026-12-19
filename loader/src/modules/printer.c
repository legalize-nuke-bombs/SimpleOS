//
// Created by nikita on 20.12.2026.
//

#include "printer.h"


static struct {
    SIMPLE_TEXT_OUTPUT_INTERFACE *output;
} printer;


void printer_create(const efi_context *efi_context) {
    printer.output = efi_context->system_table->ConOut;
    printer_clear();
}
void printer_destroy() {
    printer.output = NULL;
}

void printer_clear() {
    if (printer.output) {
        printer.output->ClearScreen(printer.output);
    }
}
void printer_print(char16_t *string) {
    if (printer.output) {
        printer.output->OutputString(printer.output, string);
    }
}