//
// Created by nikita on 20.12.2026.
//

#include "console.h"

#include "commands.h"
#include "modules/keyboard.h"
#include "modules/printer.h"


#define CONSOLE_LINE_SIZE 512

static bool console_running;


void console_stop() {
    console_running = false;
}


void console_read_line(char *line, const uint64_t capacity) {
    if (line == NULL || capacity == 0) {
        return;
    }

    uint64_t length = 0;
    while (true) {
        EFI_INPUT_KEY key;
        keyboard_wait_for_key(&key);

        if (key.UnicodeChar == u'\r' || key.UnicodeChar == u'\n') {
            line[length] = '\0';
            printer_put_char('\n');
            printer_flush();
            return;
        }
        if (key.UnicodeChar == u'\b') {
            if (length > 0) {
                length--;
                printer_print("\b \b");
            }
        } else if (key.UnicodeChar >= u' ' && key.UnicodeChar <= u'~' &&
                   length + 1 < capacity) {
            line[length++] = (char)key.UnicodeChar;
            printer_put_char((char)key.UnicodeChar);
        }
        printer_flush();
    }
}


void console_execute() {
    char line[CONSOLE_LINE_SIZE];
    console_running = true;
    printer_println("See `help` for details");

    while (console_running) {
        printer_print("> ");
        printer_flush();
        console_read_line(line, sizeof(line));
        commands_execute(line);
    }
}
