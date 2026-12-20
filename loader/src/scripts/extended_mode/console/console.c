//
// Created by nikita on 20.12.2026.
//

#include "console.h"

#include "modules/keyboard.h"
#include "modules/printer.h"


#define CONSOLE_MAX_LINE_LEN (512 - 1)


static struct {
    bool running;
    char16_t line[CONSOLE_MAX_LINE_LEN + 1];
    uint64_t line_len;
} console;


void console_execute() {
    console.running = true;
    printer_println("See `help` for details");
    printer_flush();
    while (console.running) {
        EFI_INPUT_KEY key;
        keyboard_wait_for_key(&key);
        if (console.line_len >= CONSOLE_MAX_LINE_LEN) {
            continue;
        }
        console.line[console.line_len++] = key.UnicodeChar;
        printer_put_charw(key.UnicodeChar);
        printer_flush();
    }
}