#include "printer.h"
#include <simple_runtime.h>
#include <stdlib.h>
#include <string.h>


static const uint32_t printer_color_white32 = 0xFFFFFFFF;


struct printer {
    uint64_t tab;
};


printer *printer_create(const uint64_t tab) {
    printer *this = calloc(1, sizeof(printer));
    if (this != nullptr) {
        this->tab = tab;
    }
    return this;
}
void printer_destroy(printer *this) {
    free(this);
}


bool printer_put_char(const printer *this, const char c) {
    return printer_write(this, &c, 1, printer_color_white32);
}
bool printer_print(const printer *this, const char *str) {
    return str != nullptr && printer_write(this, str, strlen(str), printer_color_white32);
}
bool printer_println(const printer *this, const char *str) {
    return printer_print(this, str) && printer_put_char(this, '\n');
}
bool printer_write(const printer *this, const char *data, const uint64_t size, const uint32_t color) {
    return this != nullptr && (data != nullptr || size == 0) && state.api->console_write(this->tab, size, data, color);
}
bool printer_flush(const printer *this) {
    return this != nullptr && state.api->console_flush(this->tab);
}
