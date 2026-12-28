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
    const char *cursor = line;
    uint64_t name_size;
    const char *name = string_next_word(&cursor, " \t\r\n", &name_size);
    if (name == NULL) {
        return;
    }
    ((char*)name)[name_size] = '\0';

    char *args = (char*)cursor;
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
    printer_printf("Unknown command. See `help` for details.\n");
}
