//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_PRINTER_TAB_H
#define SIMPLEOS_PRINTER_TAB_H

#define PRINTER_TAB_MAX_LINES 128
#define PRINTER_TAB_MAX_LINE_LENGTH (512 - 1) // For null terminator
#define PRINTER_TAB_PADDING_X 10
#define PRINTER_TAB_PADDING_Y 10
#define PRINTER_TAB_LINE_SPACING 4

#include "../../../lib/types.h"

struct printer_tab {
    char lines[PRINTER_TAB_MAX_LINES][PRINTER_TAB_MAX_LINE_LENGTH + 1];
    uint32_t first_line_index;
    uint32_t lines_count;
    uint32_t cursor_x;
};


void printer_tab_flush(struct printer_tab *this);

void printer_tab_clear(struct printer_tab *this);

void printer_tab_put_char(struct printer_tab *this, char c);
void printer_tab_print(struct printer_tab *this, const char *str);
void printer_tab_println(struct printer_tab *this, const char *str);


#endif //SIMPLEOS_PRINTER_TAB_H
