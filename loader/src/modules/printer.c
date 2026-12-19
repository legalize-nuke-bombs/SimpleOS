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

}

void printer_clear() {
    printer.output->ClearScreen(printer.output);
}
void printer_print(char16_t *string) {
    printer.output->OutputString(printer.output, string);
}