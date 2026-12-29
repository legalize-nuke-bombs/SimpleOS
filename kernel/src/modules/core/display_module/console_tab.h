//
// Created by nikita on 10.12.2026.
//

#pragma once

#define CONSOLE_TAB_BUFFER_SIZE (64 * 1024)

#include <shared/types.h>
#include <shared/tqueue.h>
#include "console_char.h"
#include <stdarg.h>

STQUEUE_DEFINE(console_chars, struct console_char, CONSOLE_TAB_BUFFER_SIZE);

struct console_tab {
    console_chars chars;
    uint64_t line_start;
    uint32_t cursor_x;
    uint32_t bg_color;
};

void console_tab_create(struct console_tab *this, const uint32_t bg_color);
void console_tab_destroy(struct console_tab *this);

void console_tab_present(const struct console_tab *this);

void console_tab_clear(struct console_tab *this);

void console_tab_put_char(struct console_tab *this, const char c, const uint32_t color);
void console_tab_vprintf(struct console_tab *this, const uint32_t color, const char *fmt, va_list args);
void console_tab_set_bg_color(struct console_tab *this, const uint32_t color);
