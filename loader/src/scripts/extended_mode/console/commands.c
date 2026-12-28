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
        printer_printf("File name is required.\n");
        return false;
    }
    if (!string16_from_ascii(args, file_name, DISK_FILE_NAME_CAPACITY)) {
        printer_printf("Invalid file name.\n");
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
        printer_printf("Expected source and destination ASCII file names.\n");
        return false;
    }
    while (is_space(*args)) {
        args++;
    }
    if (*args != '\0') {
        printer_printf("Too many arguments.\n");
        return false;
    }
    return true;
}


static void commands_help(const char *args) {
    for (uint64_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        printer_printf("%s - %s\n", commands[i].name, commands[i].description);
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
        printer_printf("Failed to list boot files.\n");
    }
}


static void commands_cat(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }

    void *data = NULL;
    uint64_t size = 0;
    EFI_STATUS status = disk_file_get_size(file_name, &size);
    if (!EFI_ERROR(status) && size >= TEXT_FILE_CAPACITY) {
        printer_printf("File must be plain text smaller than 64 KiB.\n");
        return;
    }
    if (!EFI_ERROR(status) && size > 0) {
        data = memory_allocate_heaped(&memory_loader, size);
        if (data == NULL) {
            status = EFI_OUT_OF_RESOURCES;
        }
    }
    if (!EFI_ERROR(status)) {
        const uint64_t capacity = size;
        status = disk_file_read(file_name, data, capacity, &size);
    }
    if (EFI_ERROR(status)) {
        if (data != NULL && !memory_free_heaped(&memory_loader, data)) {
            printer_printf("Failed to release file buffer.\n");
        }
        printer_printf("Failed to read file.\n");
        return;
    }

    const uint8_t *bytes = data;
    if (!text_file_is_plain(data, size)) {
        printer_printf("File must be plain text smaller than 64 KiB.\n");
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
        printer_printf("Failed to release file buffer.\n");
    }
}


static void commands_touch(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }
    if (!disk_file_create_empty(file_name)) {
        printer_printf("Failed to create file.\n");
    }
}


static void commands_cp(const char *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_names(args, source, destination)) {
        return;
    }
    if (!disk_file_copy(source, destination)) {
        printer_printf("Failed to copy file.\n");
    }
}


static void commands_mv(const char *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_names(args, source, destination)) {
        return;
    }
    if (!disk_file_rename(source, destination)) {
        printer_printf("Failed to move file.\n");
    }
}


static void commands_rm(const char *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(args, file_name)) {
        return;
    }
    if (!disk_file_delete(file_name)) {
        printer_printf("Failed to delete file.\n");
    }
}


static void commands_poweroff(const char *args) {
    if (!power_off()) {
        printer_printf("Failed to power off.\n");
    }
}


static void commands_reboot(const char *args) {
    if (!power_reboot()) {
        printer_printf("Failed to reboot.\n");
    }
}


static void commands_load(const char *args) {
    console_stop();
}


void commands_execute(char *line) {
    cmd_execute(line, commands, sizeof(commands) / sizeof(commands[0]));
}
