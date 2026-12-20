//
// Created by nikita on 20.12.2026.
//

#include "cmd.h"
#include "modules/printer.h"
#include <shared/string.h>


void cmd_execute(char *line, const cmd *commands, const uint64_t commands_num) {
    if (line == NULL || commands == NULL) {
        return;
    }
    while (is_space(*line)) {
        line++;
    }
    if (*line == '\0') {
        return;
    }

    char *name = line;
    while (*line != '\0' && !is_space(*line)) {
        line++;
    }
    if (*line != '\0') {
        *line++ = '\0';
    }

    char *args = line;
    while (is_space(*args)) {
        args++;
    }
    char *args_end = args + strlen(args);
    while (args_end > args && is_space(args_end[-1])) {
        args_end--;
    }
    *args_end = '\0';

    for (uint64_t i = 0; i < commands_num; i++) {
        if (strcmp_case_soft(name, commands[i].name) == 0) {
            commands[i].execute(args);
            return;
        }
    }
    printer_println("Unknown command. See `help` for details.");
}
