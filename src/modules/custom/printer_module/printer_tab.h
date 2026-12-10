//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_PRINTER_TAB_H
#define SIMPLEOS_PRINTER_TAB_H

#define PRINTER_TAB_BUFFER_SIZE (64 * 1024)
#define PRINTER_TAB_PADDING_X 10
#define PRINTER_TAB_PADDING_Y 10
#define PRINTER_TAB_LINE_SPACING 4

#include "../../../lib/types.h"

struct printer_tab {
    char buffer[PRINTER_TAB_BUFFER_SIZE];
    uint32_t length;
    uint32_t line_start;
    uint32_t cursor_x;
};


void printer_tab_flush(struct printer_tab *this);

void printer_tab_clear(struct printer_tab *this);

void printer_tab_put_char(struct printer_tab *this, char c);
void printer_tab_print(struct printer_tab *this, const char *str);
void printer_tab_println(struct printer_tab *this, const char *str);


#endif //SIMPLEOS_PRINTER_TAB_H
