#pragma once

#include <stdint.h>
#include "printer.h"

#define CONSOLE_LINE_MAX_LEN 1023

typedef struct console console;

console *console_create(printer *printer, uint64_t tab);
void console_destroy(console *this);

bool console_notify_key_pressed(console *this, char c, const char **line);
