#pragma once

#include <stdint.h>

typedef struct terminal terminal;

terminal *terminal_create(uint64_t tab, const char *program_path);
void terminal_destroy(terminal *this);

int terminal_run(terminal *this);
