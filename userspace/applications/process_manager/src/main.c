#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "input.h"
#include "report.h"


#define INPUT_LINE_CAPACITY 256


static void execute_command(char *line, bool *quit);
static char *next_word(char **cursor);
static bool parse_pid(const char *text, uint64_t *pid);


int main() {
    puts("SimpleOS process manager. Type 'help' for commands.");
    report_print_list();

    bool quit = false;
    while (!quit) {
        fputs("pm> ", stdout);
        if (fflush(stdout) != 0) {
            puts("process_manager: failed to flush output");
            return 1;
        }

        char line[INPUT_LINE_CAPACITY];
        const input_result result = input_read_line(line, sizeof(line));
        if (result == input_result_eof) {
            putchar('\n');
            return 0;
        }
        if (result == input_result_error) {
            puts("process_manager: failed to read standard input");
            return 1;
        }
        if (result == input_result_too_long) {
            puts("process_manager: input line is too long; command discarded");
            continue;
        }
        execute_command(line, &quit);
    }
    return 0;
}


static void execute_command(char *const line, bool *const quit) {
    char *cursor = line;
    const char *const command = next_word(&cursor);
    if (command == nullptr) {
        return;
    }
    char *const argument = next_word(&cursor);
    char *const extra = next_word(&cursor);

    if (strcmp(command, "list") == 0) {
        if (argument != nullptr) {
            puts("process_manager: usage: list");
            return;
        }
        report_print_list();
        return;
    }
    if (strcmp(command, "show") == 0) {
        if (argument == nullptr || extra != nullptr) {
            puts("process_manager: usage: show <pid>");
            return;
        }
        uint64_t pid;
        if (!parse_pid(argument, &pid)) {
            puts("process_manager: invalid PID");
            return;
        }
        report_print_process(pid);
        return;
    }
    if (strcmp(command, "help") == 0) {
        if (argument != nullptr) {
            puts("process_manager: usage: help");
            return;
        }
        report_print_help();
        return;
    }
    if (strcmp(command, "quit") == 0) {
        if (argument != nullptr) {
            puts("process_manager: usage: quit");
            return;
        }
        *quit = true;
        return;
    }
    printf("process_manager: unknown command '%s'; type 'help' for commands\n", command);
}


static char *next_word(char **const cursor) {
    char *text = *cursor;
    while (*text != '\0' && isspace((unsigned char)*text)) {
        text++;
    }
    if (*text == '\0') {
        *cursor = text;
        return nullptr;
    }

    char *const word = text;
    while (*text != '\0' && !isspace((unsigned char)*text)) {
        text++;
    }
    if (*text != '\0') {
        *text = '\0';
        text++;
    }
    *cursor = text;
    return word;
}


static bool parse_pid(const char *const text, uint64_t *const pid) {
    if (text == nullptr || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    char *end = nullptr;
    const uint64_t value = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    *pid = value;
    return true;
}
