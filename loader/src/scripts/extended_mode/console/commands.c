//
// Created by nikita on 20.12.2026.
//

#include "commands.h"
#include "cmd.h"
#include "console.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/power.h"
#include "modules/printer.h"
#include <shared/string.h>


#define COMMANDS_FILE_NAME_SIZE 256


static void commands_help(const char *args);
static void commands_ls(const char *args);
static void commands_cat(const char *args);
static void commands_poweroff(const char *args);
static void commands_reboot(const char *args);
static void commands_load(const char *args);

static const cmd commands[] = {
    {.name = "help", .description = "Show available commands", .execute = commands_help},
    {.name = "ls", .description = "List boot files", .execute = commands_ls},
    {.name = "cat", .description = "Print file contents", .execute = commands_cat},
    {.name = "poweroff", .description = "Power off the machine", .execute = commands_poweroff},
    {.name = "reboot", .description = "Reboot the machine", .execute = commands_reboot},
    {.name = "load", .description = "Continue normal boot", .execute = commands_load},
};


static bool commands_file_name_from_args(const char *input, char16_t *output) {
    if (input == NULL) {
        return false;
    }
    for (uint64_t i = 0; i < COMMANDS_FILE_NAME_SIZE; i++) {
        const uint8_t c = (uint8_t)input[i];
        if (c > 127 || c == '\\' || c == '/') {
            return false;
        }
        output[i] = (char16_t)c;
        if (c == '\0') {
            return i > 0;
        }
    }
    return false;
}


static void commands_help(const char *args) {
    for (uint64_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        printer_print(commands[i].name);
        printer_print(" - ");
        printer_println(commands[i].description);
    }
}


static void commands_ls_file(const EFI_FILE_INFO *file_info, void *user) {
    const char16_t *name = file_info->FileName;
    if (name[0] == u'.' && (name[1] == u'\0' || (name[1] == u'.' && name[2] == u'\0'))) {
        return;
    }
    printer_printw(name);
    if ((file_info->Attribute & EFI_FILE_DIRECTORY) != 0) {
        printer_put_char('\\');
    }
    printer_put_char('\n');
}

static void commands_ls(const char *args) {
    disk_directory_for_each(commands_ls_file, NULL);
}


static void commands_cat(const char *args) {
    if (args[0] == '\0') {
        printer_println("Usage: cat <file>");
        return;
    }

    char16_t file_name[COMMANDS_FILE_NAME_SIZE];
    if (!commands_file_name_from_args(args, file_name)) {
        printer_println("Invalid file name.");
        return;
    }

    void *data = NULL;
    uint64_t size = 0;
    if (!disk_file_read_simple(file_name, &data, &size, &memory_loader)) {
        printer_println("Failed to read file.");
        return;
    }

    const uint8_t *bytes = data;
    for (uint64_t i = 0; i < size; i++) {
        printer_put_charw(bytes[i] == 0 ? u'?' : bytes[i]);
    }
    if (size > 0 && bytes[size - 1] != '\n') {
        printer_put_char('\n');
    }
    if (data != NULL && !memory_free_heaped(&memory_loader, data)) {
        printer_println("Failed to release file buffer.");
    }
}


static void commands_poweroff(const char *args) {
    if (!power_off()) {
        printer_println("Failed to power off.");
    }
}

static void commands_reboot(const char *args) {
    if (!power_reboot()) {
        printer_println("Failed to reboot.");
    }
}

static void commands_load(const char *args) {
    console_stop();
}


void commands_execute(char *line) {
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

    for (uint64_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        if (strcmp_case_soft(name, commands[i].name) == 0) {
            commands[i].execute(args);
            return;
        }
    }
    printer_println("Unknown command. See `help` for details.");
}
