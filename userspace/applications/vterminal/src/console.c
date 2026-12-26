#include "console.h"
#include <simple_runtime.h>
#include <stdio.h>


static void console_welcome(console *this, uint64_t tab);


void console_create(console *this, printer *printer, const uint64_t tab) {
    this->printer = printer;
    this->line_len = 0;
    console_welcome(this, tab);
    console_prompt(this);
}
void console_destroy(console *this) {

}

const char *console_notify_key_pressed(console *this, const char c) {
    if ((c != '\b' && c != '\n' && this->line_len >= CONSOLE_LINE_MAX_LEN) || (c == '\b' && this->line_len == 0)) {
        return NULL;
    }

    printer_put_char(this->printer, c);
    printer_flush(this->printer);
    if (c == '\n') {
        this->line[this->line_len] = '\0';
        this->line_len = 0;
        return this->line;
    }
    if (c == '\b') {
        this->line_len--;
    }
    else {
        this->line[this->line_len++] = c;
    }
    return NULL;
}
void console_prompt(console *this) {
    printer_put_char(this->printer, '>');
    printer_flush(this->printer);
}


static void console_welcome(console *this, const uint64_t tab) {
    const char *os_name = state.api->os_name();
    const char *os_version = state.api->os_version();
    char line[CONSOLE_LINE_MAX_LEN + 1];
    snprintf(line, sizeof(line), "%s %s tty%llu\n\n", os_name, os_version, (unsigned long long)(tab + 1));
    printer_print(this->printer, line);
    printer_flush(this->printer);
}
