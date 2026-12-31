#include "console.h"
#include <simple_runtime.h>
#include <inttypes.h>
#include <stdio.h>


static bool console_welcome(console *this, uint64_t tab);


bool console_create(console *this, printer *printer, const uint64_t tab) {
    this->printer = printer;
    this->line_len = 0;
    this->line[0] = '\0';
    return console_welcome(this, tab) && console_prompt(this) && printer_flush(this->printer);
}
void console_destroy(console *this) {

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
bool console_prompt(console *this) {
    return printer_put_char(this->printer, '>');
}


static bool console_welcome(console *this, const uint64_t tab) {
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
