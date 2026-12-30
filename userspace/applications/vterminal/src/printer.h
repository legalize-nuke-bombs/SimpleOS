#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint64_t tab;
} printer;

void printer_create(printer *this, uint64_t tab);
void printer_destroy(printer *this);

bool printer_put_char(printer *this, char c);
bool printer_print(printer *this, const char *str);
bool printer_println(printer *this, const char *str);
bool printer_write(printer *this, const char *data, uint64_t size, uint32_t color);
bool printer_flush(printer *this);
