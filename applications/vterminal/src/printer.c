//
// Created by nikita on 23.12.2026.
//

#include "printer.h"
#include <simple_runtime.h>
#include "args.h"


static const uint32_t color_white32 = 0xFFFFFFFF;


void printer_create() {

}
void printer_destroy() {

}

void printer_put_char(const char c) {
    const char message[2] = {c, '\0'};
    state.api->console_print(args_tab, message, color_white32);
}
void printer_print(const char* str) {
    state.api->console_print(args_tab, str, color_white32);
}
void printer_println(const char* str) {
    printer_print(str);
    printer_put_char('\n');
}
void printer_flush() {
    state.api->console_flush(args_tab);
}