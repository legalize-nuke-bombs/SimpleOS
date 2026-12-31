//
// Created by nikita on 20.12.2026.
//

#include "printer.h"
#include <shared/string/printf/printf.h>


#define PRINTER_BUFFER_CAPACITY (8 * 1024)


static struct {
    SIMPLE_TEXT_OUTPUT_INTERFACE *output;
    bool clean;
    char16_t buffer[PRINTER_BUFFER_CAPACITY];
    uint64_t buffer_len;
} printer;


static void printer_format_put_char(char c, void *context);


void printer_create(const efi_context *efi_context) {
    printer.output = efi_context->system_table->ConOut;
    printer.clean = false;
    printer.buffer_len = 0;
}
void printer_destroy() {
    printer_flush();
    printer.output = nullptr;
    printer.clean = false;
    printer.buffer_len = 0;
}


bool printer_clear() {
    if (printer.output == nullptr) {
        return false;
    }
    const bool flushed = printer_flush();
    const EFI_STATUS status = printer.output->ClearScreen(printer.output);
    printer.clean = true;
    return flushed && !EFI_ERROR(status);
}


bool printer_get_size(uint64_t *columns, uint64_t *rows) {
    if (printer.output == nullptr || printer.output->Mode == nullptr || columns == nullptr || rows == nullptr) {
        return false;
    }

    UINTN output_columns;
    UINTN output_rows;
    const EFI_STATUS status = printer.output->QueryMode(
        printer.output,
        printer.output->Mode->Mode,
        &output_columns,
        &output_rows
    );
    if (EFI_ERROR(status)) {
        return false;
    }
    *columns = output_columns;
    *rows = output_rows;
    return true;
}


bool printer_set_cursor_position(const uint64_t column, const uint64_t row) {
    if (printer.output == nullptr || !printer_flush()) {
        return false;
    }
    const EFI_STATUS status = printer.output->SetCursorPosition(printer.output, column, row);
    return !EFI_ERROR(status);
}
bool printer_set_cursor_visible(const bool visible) {
    if (printer.output == nullptr || !printer_flush()) {
        return false;
    }
    const EFI_STATUS status = printer.output->EnableCursor(printer.output, visible);
    return !EFI_ERROR(status);
}


bool printer_flush() {
    if (printer.output == nullptr) {
        return false;
    }
    if (printer.buffer_len == 0) {
        return true;
    }

    printer.buffer[printer.buffer_len] = u'\0';
    const EFI_STATUS status = printer.output->OutputString(printer.output, printer.buffer);
    printer.buffer_len = 0;
    return !EFI_ERROR(status);
}


void printer_put_char(const char c) {
    printer_put_charw((char16_t)(uint8_t)c);
}
void printer_put_charw(const char16_t c) {
    if (printer.output == nullptr || c == u'\0') {
        return;
    }
    if (!printer.clean) {
        printer_clear();
    }

    const uint64_t extra = c == u'\n' ? 2 : 1;
    if (printer.buffer_len + extra > PRINTER_BUFFER_CAPACITY - 1) {
        printer_flush();
    }
    if (c == u'\n') {
        printer.buffer[printer.buffer_len++] = u'\r';
    }
    printer.buffer[printer.buffer_len++] = c;
}


void printer_printf(const char *fmt, ...) {
    if (printer.output == nullptr || fmt == nullptr) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    vfctprintf(printer_format_put_char, nullptr, fmt, args);
    va_end(args);
}


void printer_printw(const char16_t *str) {
    if (printer.output == nullptr || str == nullptr) {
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


static void printer_format_put_char(const char c, void *context) {
    printer_put_char(c);
}
