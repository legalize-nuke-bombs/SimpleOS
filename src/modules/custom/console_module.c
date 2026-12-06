//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "efi_printer_module.h"
#include "../../core/version.h"


static void console_module_on_create();
static void console_module_on_destroy();
static void console_module_on_start();
const struct module_vtable console_module_vtable = {
    .name = "console_module",
    .on_create = console_module_on_create,
    .on_destroy = console_module_on_destroy,
    .on_start = console_module_on_start
};

struct console_module {
    struct module base;
} console_module;


static void console_module_on_create() {

}
static void console_module_on_destroy() {

}



static void console_module_on_start() {
    efi_printer_module_print("SimpleOS ");
    efi_printer_module_print(VERSION_STR);
    efi_printer_module_put_char('\n');
    efi_printer_module_put_char('#');
    efi_printer_module_flush();
}