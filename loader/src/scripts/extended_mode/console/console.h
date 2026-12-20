//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_H
#define SIMPLEOS_CONSOLE_H

#include <shared/types.h>

void console_execute();
void console_stop();
void console_read_line(char *line, uint64_t capacity);

#endif //SIMPLEOS_CONSOLE_H
