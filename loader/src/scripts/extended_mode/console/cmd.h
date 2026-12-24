//
// Created by nikita on 20.12.2026.
//

#pragma once

#include <shared/types.h>

typedef struct {
    const char *name;
    const char *description;
    void (*execute)(const char *args);
} cmd;

void cmd_execute(char *line, const cmd *commands, uint64_t commands_num);
