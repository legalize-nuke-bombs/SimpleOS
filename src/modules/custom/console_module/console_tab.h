//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_TAB_H
#define SIMPLEOS_CONSOLE_TAB_H

#define CONSOLE_TAB_BUFFER_SIZE (64 * 1024)
#define CONSOLE_TAB_PADDING_X 10
#define CONSOLE_TAB_PADDING_Y 10
#define CONSOLE_TAB_LINE_SPACING 4

#include "../../../lib/types.h"

struct console_tab {
    char buffer[CONSOLE_TAB_BUFFER_SIZE];
    uint32_t length;
    uint32_t line_start;
    uint32_t cursor_x;
};


void console_tab_present(const struct console_tab *this);

void console_tab_clear(struct console_tab *this);

void console_tab_put_char(struct console_tab *this, char c);
void console_tab_print(struct console_tab *this, const char *str);
void console_tab_println(struct console_tab *this, const char *str);


#endif //SIMPLEOS_CONSOLE_TAB_H
