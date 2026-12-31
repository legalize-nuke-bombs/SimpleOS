//
// Created by nikita on 20.12.2026.
//

#include "console.h"

#include "commands.h"
#include "modules/keyboard.h"
#include "modules/printer.h"


#define CONSOLE_LINE_SIZE 512


static bool console_read_line(char *line, uint64_t capacity);


void console_execute() {
    char line[CONSOLE_LINE_SIZE];
    while (true) {
        printer_printf("> ");
        printer_flush();
        if (!console_read_line(line, sizeof(line))) {
            return;
        }
        if (line[0] && commands_execute(line)) {
            return;
        }
    }
}


static bool console_read_line(char *line, const uint64_t capacity) {
    if (line == nullptr || capacity == 0) {
        return false;
    }
    line[0] = '\0';

    uint64_t length = 0;
    bool overflow = false;
    while (true) {
        EFI_INPUT_KEY key;
        const EFI_STATUS status = keyboard_wait_for_key(&key);
        if (EFI_ERROR(status)) {
            printer_printf("Keyboard input failed.\n");
            printer_flush();
            return false;
        }

        if (key.UnicodeChar == u'\r' || key.UnicodeChar == u'\n') {
            if (overflow) {
                line[0] = '\0';
                printer_printf("\nInput line too long; command discarded.\n");
                printer_flush();
                return true;
            }
            line[length] = '\0';
            printer_put_char('\n');
            printer_flush();
            return true;
        }
        if (key.UnicodeChar == u'\b') {
            if (length > 0) {
                length--;
                printer_printf("\b \b");
            }
        }
        else if (key.UnicodeChar >= u' ' && key.UnicodeChar <= u'~') {
            if (length + 1 < capacity) {
                line[length++] = (char)key.UnicodeChar;
                printer_put_char((char)key.UnicodeChar);
            }
            else {
                overflow = true;
            }
        }
        printer_flush();
    }
}
