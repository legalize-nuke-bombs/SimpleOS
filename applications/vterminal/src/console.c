//
// Created by nikita on 23.12.2026.
//

#include "console.h"
#include <simple_runtime.h>
#include <stdio.h>
#include "args.h"
#include "printer.h"


#define LINE_MAX_LEN (1024 - 1)


static struct {
    char line[LINE_MAX_LEN + 1];
    uint64_t line_len;
} console;


static void console_welcome();
static void console_execute_current_line();
static void console_step();


void console_create() {
    console_welcome();
    console_step();
}
void console_destroy() {

}


void console_notify_key_pressed(const char c) {
    if ((c != '\b' && c != '\n' && console.line_len >= LINE_MAX_LEN) || (c == '\b' && console.line_len == 0)) {
        return;
    }
    printer_put_char(c);
    printer_flush();
    if (c == '\n') {
        console.line[console.line_len] = '\0';
        console_execute_current_line();
        console_step();
        console.line_len = 0;
    }
    else if (c == '\b') {
        console.line_len--;
    }
    else {
        console.line[console.line_len++] = c;
    }
}



static void console_welcome() {
    const char* os_name = state.api->os_name();
    const char* os_version = state.api->os_version();
    char line[LINE_MAX_LEN + 1];
    snprintf(line, sizeof(line), "%s %s tty%llu\n\n", os_name, os_version, (unsigned long long)(args_tab + 1));
    printer_print(line);
    printer_flush();
}

static void console_execute_current_line() {
    // Not implemented yet
}

static void console_step() {
    printer_put_char('>');
    printer_flush();
}