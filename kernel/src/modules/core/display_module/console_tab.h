//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_TAB_H
#define SIMPLEOS_CONSOLE_TAB_H

#define CONSOLE_TAB_BUFFER_SIZE (64 * 1024)
#define CONSOLE_TAB_PADDING_X 8
#define CONSOLE_TAB_PADDING_Y 8

#include <shared/types.h>
#include "console_char.h"
#include <shared/string.h>

struct console_tab {
    struct console_char buffer[CONSOLE_TAB_BUFFER_SIZE];
    uint32_t length;
    uint32_t line_start;
    uint32_t cursor_x;
    uint32_t bg_color;

    uint64_t owner_pid;
    bool kernel_only;
};

void console_tab_create(struct console_tab *this, uint32_t bg_color, bool kernel_only);
void console_tab_destroy(struct console_tab *this);

void console_tab_present(const struct console_tab *this);

void console_tab_clear(struct console_tab *this);

void console_tab_put_char(struct console_tab *this, char c, uint32_t color);
void console_tab_vprintf(struct console_tab *this, uint32_t color, const char *fmt, va_list args);
void console_tab_set_bg_color(struct console_tab *this, uint32_t color);

bool console_tab_try_book(struct console_tab *this, uint64_t owner_pid);
bool console_tab_try_release(struct console_tab *this, uint64_t owner_pid);
bool console_tab_has_access(const struct console_tab *this, uint64_t owner_pid);


#endif //SIMPLEOS_CONSOLE_TAB_H
