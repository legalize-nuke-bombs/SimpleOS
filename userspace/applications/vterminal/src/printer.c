#include "printer.h"
#include <simple_runtime.h>
#include <string.h>


static const uint32_t color_white32 = 0xFFFFFFFF;


void printer_create(printer *this, const uint64_t tab) {
    this->tab = tab;
}
void printer_destroy(printer *this) {

}

void printer_put_char(printer *this, const char c) {
    printer_write(this, &c, 1, color_white32);
}
void printer_print(printer *this, const char *str) {
    if (str != NULL) {
        printer_write(this, str, strlen(str), color_white32);
    }
}
void printer_println(printer *this, const char *str) {
    printer_print(this, str);
    printer_put_char(this, '\n');
}
bool printer_write(printer *this, const char *data, const uint64_t size, const uint32_t color) {
    return this != NULL && (data != NULL || size == 0) && state.api->console_write(this->tab, size, data, color);
}
void printer_flush(printer *this) {
    state.api->console_flush(this->tab);
}
