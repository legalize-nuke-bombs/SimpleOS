#include "printer.h"
#include <simple_runtime.h>
#include <string.h>


static const uint32_t printer_color_white32 = 0xFFFFFFFF;


void printer_create(printer *this, const uint64_t tab) {
    this->tab = tab;
}
void printer_destroy(printer *this) {

}

bool printer_put_char(printer *this, const char c) {
    return printer_write(this, &c, 1, printer_color_white32);
}
bool printer_print(printer *this, const char *str) {
    return str != nullptr && printer_write(this, str, strlen(str), printer_color_white32);
}
bool printer_println(printer *this, const char *str) {
    return printer_print(this, str) && printer_put_char(this, '\n');
}
bool printer_write(printer *this, const char *data, const uint64_t size, const uint32_t color) {
    return this != nullptr && (data != nullptr || size == 0) && state.api->console_write(this->tab, size, data, color);
}
bool printer_flush(printer *this) {
    return this != nullptr && state.api->console_flush(this->tab);
}
