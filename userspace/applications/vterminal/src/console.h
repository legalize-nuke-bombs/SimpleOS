#pragma once

#include "printer.h"

#define CONSOLE_LINE_MAX_LEN (1024 - 1)

typedef struct {
    printer *printer;
    char line[CONSOLE_LINE_MAX_LEN + 1];
    uint64_t line_len;
} console;

void console_create(console *this, printer *printer, uint64_t tab);
void console_destroy(console *this);

const char *console_notify_key_pressed(console *this, char c);
void console_prompt(console *this);
