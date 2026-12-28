//
// Created by nikita on 20.12.2026.
//

#include "commands.h"
#include "cmd.h"
#include "console.h"
#include "editor.h"
#include "text_file.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/power.h"
#include "modules/printer.h"
#include <shared/string.h>


static void commands_help(const char *args);
static void commands_ls(const char *args);
static void commands_cat(const char *args);
static void commands_touch(const char *args);
static void commands_cp(const char *args);
static void commands_mv(const char *args);
static void commands_rm(const char *args);
static void commands_poweroff(const char *args);
static void commands_reboot(const char *args);
static void commands_load(const char *args);

static const cmd commands[] = {
    {.name = "help", .description = "Show available commands", .execute = commands_help},
    {.name = "ls", .description = "List boot files", .execute = commands_ls},
    {.name = "cat", .description = "Print text file content", .execute = commands_cat},
    {.name = "edit", .description = "Edit a text file", .execute = editor_execute},
    {.name = "touch", .description = "Create an empty file if absent", .execute = commands_touch},
    {.name = "cp", .description = "Copy a file", .execute = commands_cp},
    {.name = "mv", .description = "Move or rename a file", .execute = commands_mv},
    {.name = "rm", .description = "Delete a file", .execute = commands_rm},
    {.name = "poweroff", .description = "Power off the machine", .execute = commands_poweroff},
    {.name = "reboot", .description = "Reboot the machine", .execute = commands_reboot},
    {.name = "load", .description = "Continue normal boot", .execute = commands_load},
};


static bool commands_file_name(const char *args, char16_t *file_name) {
    if (args[0] == '\0') {
        printer_println("File name is required.");
        return false;
    }
    if (!string16_from_ascii(args, file_name, DISK_FILE_NAME_CAPACITY)) {
        printer_println("Invalid file name.");
        return false;
    }
    return true;
}


static bool commands_next_file_name(const char **args, char16_t *file_name) {
    while (is_space(**args)) {
        (*args)++;
    }
    const char *start = *args;
    while (**args != '\0' && !is_space(**args)) {
        (*args)++;
    }

    const uint64_t size = (uint64_t)(*args - start);
    if (size == 0 || size >= DISK_FILE_NAME_CAPACITY) {
        return false;
    }
    for (uint64_t i = 0; i < size; i++) {
        const uint8_t c = (uint8_t)start[i];
        if (c > 127) {
            return false;
        }
        file_name[i] = (char16_t)c;
    }
    file_name[size] = u'\0';
    return true;
}


static bool commands_file_names(const char *args, char16_t *source, char16_t *destination) {
    if (!commands_next_file_name(&args, source) || !commands_next_file_name(&args, destination)) {
        printer_println("Expected source and destination ASCII file names.");
        return false;
    }
    while (is_space(*args)) {
        args++;
    }
    if (*args != '\0') {
        printer_println("Too many arguments.");
        return false;
    }
    return true;
}


static void commands_help(const char *args) {
    for (uint64_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        printer_print(commands[i].name);
        printer_print(" - ");
        printer_println(commands[i].description);
    }
}


static bool commands_ls_file(const EFI_FILE_INFO *file_info, void *user) {
    printer_printw(file_info->FileName);
    if (file_info->Attribute & EFI_FILE_DIRECTORY) {
        printer_put_char('\\');
    }
    printer_put_char('\n');
    return true;
}

static void commands_ls(const char *args) {
    if (EFI_ERROR(disk_directory_for_each(commands_ls_file, NULL))) {
        printer_println("Failed to list boot files.");
    }
}


static void commands_cat(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }

    void *data = NULL;
    uint64_t size = 0;
    if (!disk_file_read_alloc(file_name, &data, &size, &memory_loader)) {
        if (data != NULL && !memory_free_heaped(&memory_loader, data)) {
            printer_println("Failed to release file buffer.");
        }
        printer_println("Failed to read file.");
        return;
    }

    const uint8_t *bytes = data;
    if (!text_file_is_plain(data, size)) {
        printer_println("File must be plain text smaller than 64 KiB.");
    }
    else {
        for (uint64_t i = 0; i < size; i++) {
            printer_put_charw(bytes[i]);
        }
        if (size > 0 && bytes[size - 1] != '\n') {
            printer_put_char('\n');
        }
    }
    if (data != NULL && !memory_free_heaped(&memory_loader, data)) {
        printer_println("Failed to release file buffer.");
    }
}


static void commands_touch(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }
    if (!disk_file_create_empty(file_name)) {
        printer_println("Failed to create file.");
    }
}


static void commands_cp(const char *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_names(args, source, destination)) {
        return;
    }
    if (!disk_file_copy(source, destination)) {
        printer_println("Failed to copy file.");
    }
}


static void commands_mv(const char *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_names(args, source, destination)) {
        return;
    }
    if (!disk_file_rename(source, destination)) {
        printer_println("Failed to move file.");
    }
}


static void commands_rm(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }
    if (!disk_file_delete(file_name)) {
        printer_println("Failed to delete file.");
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
    cmd_execute(line, commands, sizeof(commands) / sizeof(commands[0]));
}
