#pragma once

#include <stdint.h>
#include "printer.h"

#define CONSOLE_LINE_MAX_LEN 1023
#define EXECUTIONER_INPUT_CAPACITY (CONSOLE_LINE_MAX_LEN + 1)

typedef struct {
    printer *printer;
    char line[CONSOLE_LINE_MAX_LEN + 1];
    uint64_t line_len;
} console;

bool console_create(console *this, printer *printer, uint64_t tab);
void console_destroy(console *this);

bool console_notify_key_pressed(console *this, char c, const char **line);
bool console_prompt(console *this);
