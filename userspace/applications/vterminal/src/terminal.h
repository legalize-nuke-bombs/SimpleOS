#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct terminal terminal;

terminal *terminal_create(uint64_t tab);
void terminal_destroy(terminal *this);

bool terminal_run(terminal *this);
