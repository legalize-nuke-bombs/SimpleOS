//
// Created by nikita on 20.12.2026.
//

#include "printer.h"


#define PRINTER_BUFFER_MAX_LEN (8 * 1024 - 1)


static struct {
    SIMPLE_TEXT_OUTPUT_INTERFACE *output;
    bool clean;
    char16_t buffer[PRINTER_BUFFER_MAX_LEN + 1];
    uint64_t buffer_len;
} printer;


void printer_create(const efi_context *efi_context) {
    printer.output = efi_context->system_table->ConOut;
}
void printer_destroy() {
    printer.output = NULL;
}

void printer_clear() {
    if (!printer.output) {
        return;
    }
    printer.output->ClearScreen(printer.output);
    printer.clean = true;
}

void printer_flush() {
    if (!printer.output || printer.buffer_len == 0) {
        return;
    }
    printer.buffer[printer.buffer_len] = '\0';
    printer.output->OutputString(printer.output, printer.buffer);
    printer.buffer_len = 0;
}

void printer_put_char(const char c) {
    if (!printer.output) {
        return;
    }
    printer_put_charw(c);
}
void printer_put_charw(char16_t c) {
    if (!printer.output) {
        return;
    }
    if (!printer.clean) {
        printer_clear();
    }
    if (printer.buffer_len >= PRINTER_BUFFER_MAX_LEN) {
        printer_flush();
    }
    if (c == '\n') {
        printer_put_charw('\r');
    }
    printer.buffer[printer.buffer_len] = c;
    printer.buffer_len++;
}

void printer_print(const char *str) {
    if (!printer.output || !str) {
        return;
    }
    for (uint64_t i = 0; true; i++) {
        const char c = str[i];
        if (c == '\0') {
            return;
        }
        printer_put_char(c);
    }
}
void printer_println(const char *str) {
    if (!printer.output || !str) {
        return;
    }
    printer_print(str);
    printer_put_char('\n');
}

void printer_printw(const char16_t *str) {
    if (!printer.output || !str) {
        return;
    }
    for (uint64_t i = 0; true; i++) {
        const char16_t c = str[i];
        if (c == u'\0') {
            return;
        }
        printer_put_charw(c);
    }
}
void printer_printwln(const char16_t *str) {
    if (!printer.output || !str) {
        return;
    }
    printer_printw(str);
    printer_put_charw(u'\n');
}