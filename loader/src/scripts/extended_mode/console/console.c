//
// Created by nikita on 20.12.2026.
//

#include "console.h"

#include "commands.h"
#include "modules/keyboard.h"
#include "modules/printer.h"


#define CONSOLE_MAX_LINE_LEN (512 - 1)


static struct {
    bool running;
    char line[CONSOLE_MAX_LINE_LEN + 1];
    uint64_t line_len;
} console;


void console_stop() {
    console.running = false;
}


void console_execute() {
    console.running = true;
    console.line_len = 0;
    printer_println("See `help` for details");
    printer_print("> ");
    printer_flush();

    while (console.running) {
        EFI_INPUT_KEY key;
        keyboard_wait_for_key(&key);

        if (key.UnicodeChar == u'\r' || key.UnicodeChar == u'\n') {
            console.line[console.line_len] = '\0';
            printer_put_char('\n');
            printer_flush();
            commands_execute(console.line);
            console.line_len = 0;
            if (console.running) {
                printer_print("> ");
            }
        } else if (key.UnicodeChar == u'\b') {
            if (console.line_len > 0) {
                console.line_len--;
                printer_print("\b \b");
            }
        } else if (key.UnicodeChar >= u' ' && key.UnicodeChar <= u'~' &&
                   console.line_len < CONSOLE_MAX_LINE_LEN) {
            console.line[console.line_len++] = (char)key.UnicodeChar;
            printer_put_char((char)key.UnicodeChar);
        }
        printer_flush();
    }
}
