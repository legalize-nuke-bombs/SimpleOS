#include "console.h"
#include <simple_runtime.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>


struct console {
    printer *printer;
    char line[CONSOLE_LINE_MAX_LEN + 1];
    uint64_t line_len;
};


static bool console_welcome(const console *this, uint64_t tab);


console *console_create(printer *printer, const uint64_t tab) {
    console *this = calloc(1, sizeof(console));
    if (this == nullptr) {
        return nullptr;
    }
    this->printer = printer;
    if (!console_welcome(this, tab) || !printer_flush(this->printer)) {
        console_destroy(this);
        return nullptr;
    }
    return this;
}
void console_destroy(console *this) {
    free(this);
}


bool console_notify_key_pressed(console *this, const char c, const char **line) {
    *line = nullptr;
    if (c == '\0' || (c != '\b' && c != '\n' && this->line_len >= CONSOLE_LINE_MAX_LEN) || (c == '\b' && this->line_len == 0)) {
        return true;
    }
    if (!printer_put_char(this->printer, c)) {
        return false;
    }

    if (c == '\n') {
        this->line[this->line_len] = '\0';
        this->line_len = 0;
        *line = this->line;
        return true;
    }
    if (c == '\b') {
        this->line_len--;
    }
    else {
        this->line[this->line_len++] = c;
    }
    this->line[this->line_len] = '\0';
    return true;
}


static bool console_welcome(const console *this, const uint64_t tab) {
    const char *os_name;
    const char *os_version;
    state.api->os_name(&os_name, &os_version);
    char tty[64];
    snprintf(tty, sizeof(tty), "tty%" PRIu64 "\n\n", tab + 1);
    return printer_print(this->printer, os_name) &&
        printer_put_char(this->printer, ' ') &&
        printer_print(this->printer, os_version) &&
        printer_put_char(this->printer, ' ') &&
        printer_print(this->printer, tty);
}
