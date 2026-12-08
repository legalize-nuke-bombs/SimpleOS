//
// Created by nikita on 06.12.2026.
//

#include "efi_printer_module.h"
#include "../../core/engine.h"
#include "../../core/engine_context.h"
#include <efi.h>

#define EFI_PRINTER_MODULE_BUFFER_SIZE 10240

static void efi_printer_module_on_create();
static void efi_printer_module_on_destroy();
const struct module_vtable efi_printer_module_vtable = {
    .name = "efi_printer",
    .on_create = efi_printer_module_on_create,
    .on_destroy = efi_printer_module_on_destroy
};

struct efi_printer_module {
    struct module base;
    SIMPLE_TEXT_OUTPUT_INTERFACE *out;
    char16_t buffer[EFI_PRINTER_MODULE_BUFFER_SIZE];
    uint16_t buffer_len;
} efi_printer_module;


static void efi_printer_module_on_create() {
    const struct engine_context *context = engine_get_context();
    const EFI_SYSTEM_TABLE *system_table = context->system_table;
    efi_printer_module.out = system_table->ConOut;
}
static void efi_printer_module_on_destroy() {

}


void efi_printer_module_clear() {
    efi_printer_module.out->ClearScreen(efi_printer_module.out);
}
void efi_printer_module_flush() {
    if (efi_printer_module.buffer_len == 0 || (efi_printer_module.out == NULL && efi_printer_module.buffer_len + 1 < EFI_PRINTER_MODULE_BUFFER_SIZE)) {
        return;
    }
    efi_printer_module.buffer[efi_printer_module.buffer_len] = '\0';
    if (efi_printer_module.out) efi_printer_module.out->OutputString(efi_printer_module.out, efi_printer_module.buffer);
    efi_printer_module.buffer_len = 0;
}


void efi_printer_module_put_char(const char c) {
    efi_printer_module_put_char16((char16_t)c);
}
void efi_printer_module_put_char16(const char16_t c) {
    if (c == u'\n') {
        efi_printer_module_put_char('\r');
    }
    if (efi_printer_module.buffer_len + 1 >= EFI_PRINTER_MODULE_BUFFER_SIZE) {
        efi_printer_module_flush();
    }
    efi_printer_module.buffer[efi_printer_module.buffer_len] = c;
    efi_printer_module.buffer_len++;
}

void efi_printer_module_print(const char *str) {
    while (true) {
        const char ch = *str;
        if (ch == '\0') {
            break;
        }
        efi_printer_module_put_char(ch);
        str++;
    }
}
void efi_printer_module_print16(const char16_t *str) {
    while (true) {
        const char16_t char16 = *str;
        if (char16 == '\0') {
            break;
        }
        efi_printer_module_put_char16(char16);
        str++;
    }
}

void efi_printer_module_println(const char *str) {
    efi_printer_module_print(str);
    efi_printer_module_put_char('\n');
}
void efi_printer_module_println16(const char16_t *str) {
    efi_printer_module_print16(str);
    efi_printer_module_put_char16(u'\n');
}