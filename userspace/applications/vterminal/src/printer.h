#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct printer printer;

printer *printer_create(uint64_t tab);
void printer_destroy(printer *this);

bool printer_put_char(const printer *this, char c);
bool printer_print(const printer *this, const char *str);
bool printer_println(const printer *this, const char *str);
bool printer_write(const printer *this, const char *data, uint64_t size, uint32_t color);
bool printer_flush(const printer *this);
