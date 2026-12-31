//
// Created by nikita on 20.12.2026.
//

#include "commands.h"
#include "editor.h"
#include "text_file.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/power.h"
#include "modules/printer.h"
#include <shared/string.h>


#define COMMANDS_WORDS_CAPACITY 4


typedef struct command_argument {
    const char *data;
    uint64_t size;
} command_argument;

typedef struct command {
    const char *name;
    const char *description;
    const char *usage;
    uint64_t arguments_num;
    bool (*execute)(const command_argument *args);
} command;


static bool commands_help(const command_argument *args);
static bool commands_ls(const command_argument *args);
static bool commands_cat(const command_argument *args);
static bool commands_edit(const command_argument *args);
static bool commands_touch(const command_argument *args);
static bool commands_cp(const command_argument *args);
static bool commands_mv(const command_argument *args);
static bool commands_rm(const command_argument *args);
static bool commands_poweroff(const command_argument *args);
static bool commands_reboot(const command_argument *args);
static bool commands_load(const command_argument *args);
static bool commands_word_equals(const command_argument *word, const char *name);
static bool commands_file_name(const command_argument *argument, char16_t *file_name);
static const char* commands_disk_error_message(EFI_STATUS status);
static void commands_print_disk_error(const char *action, const char16_t *source, const char16_t *destination, EFI_STATUS status);
static bool commands_ls_file(const EFI_FILE_INFO *file_info, void *user);

static const command commands[] = {
    {.name = "help", .description = "Show available commands", .usage = "help", .arguments_num = 0, .execute = commands_help},
    {.name = "ls", .description = "List boot files", .usage = "ls", .arguments_num = 0, .execute = commands_ls},
    {.name = "cat", .description = "Print text file content", .usage = "cat <name>", .arguments_num = 1, .execute = commands_cat},
    {.name = "edit", .description = "Edit or create a text file", .usage = "edit <name>", .arguments_num = 1, .execute = commands_edit},
    {.name = "touch", .description = "Create an empty file if absent", .usage = "touch <name>", .arguments_num = 1, .execute = commands_touch},
    {.name = "cp", .description = "Copy a file", .usage = "cp <source> <destination>", .arguments_num = 2, .execute = commands_cp},
    {.name = "mv", .description = "Move or rename a file", .usage = "mv <source> <destination>", .arguments_num = 2, .execute = commands_mv},
    {.name = "rm", .description = "Delete a file", .usage = "rm <name>", .arguments_num = 1, .execute = commands_rm},
    {.name = "poweroff", .description = "Power off the machine", .usage = "poweroff", .arguments_num = 0, .execute = commands_poweroff},
    {.name = "reboot", .description = "Reboot the machine", .usage = "reboot", .arguments_num = 0, .execute = commands_reboot},
    {.name = "load", .description = "Continue normal boot", .usage = "load", .arguments_num = 0, .execute = commands_load},
};
static const uint64_t commands_num = sizeof(commands) / sizeof(commands[0]);


bool commands_execute(const char *line) {
    if (line == nullptr) {
        return false;
    }

    const char *cursor = line;
    command_argument words[COMMANDS_WORDS_CAPACITY];
    uint64_t words_num = 0;
    while (words_num < COMMANDS_WORDS_CAPACITY) {
        uint64_t word_size = 0;
        const char *word = string_next_word(&cursor, " \t\r\n", &word_size);
        if (word == nullptr) {
            break;
        }
        words[words_num++] = (command_argument){
            .data = word,
            .size = word_size,
        };
    }
    if (words_num == 0) {
        return false;
    }

    for (uint64_t i = 0; i < commands_num; i++) {
        if (!commands_word_equals(&words[0], commands[i].name)) {
            continue;
        }
        if (words_num - 1 != commands[i].arguments_num) {
            printer_printf("Usage: %s\n", commands[i].usage);
            return false;
        }
        return commands[i].execute(&words[1]);
    }
    printer_printf("Unknown command. Type help for details.\n");
    return false;
}


static bool commands_help(const command_argument *args) {
    for (uint64_t i = 0; i < commands_num; i++) {
        printer_printf("%s - %s\n", commands[i].usage, commands[i].description);
    }
    return false;
}


static bool commands_ls(const command_argument *args) {
    const EFI_STATUS status = disk_directory_for_each(commands_ls_file, nullptr);
    if (EFI_ERROR(status)) {
        printer_printf("Failed to list boot files, status=0x%llX.\n", (unsigned long long)status);
    }
    return false;
}


static bool commands_cat(const command_argument *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], file_name)) {
        return false;
    }

    void *data = nullptr;
    uint64_t size = 0;
    EFI_STATUS status = disk_file_get_size(file_name, &size);
    if (!EFI_ERROR(status) && size >= TEXT_FILE_CAPACITY) {
        printer_printf("File must be plain text smaller than 64 KiB.\n");
        return false;
    }
    if (!EFI_ERROR(status) && size > 0) {
        data = memory_allocate_heaped(&memory_loader, size);
        if (data == nullptr) {
            status = EFI_OUT_OF_RESOURCES;
        }
    }
    if (!EFI_ERROR(status)) {
        const uint64_t capacity = size;
        status = disk_file_read(file_name, data, capacity, &size);
    }
    if (EFI_ERROR(status)) {
        if (data != nullptr && !memory_free_heaped(&memory_loader, data)) {
            printer_printf("Failed to release file buffer.\n");
        }
        commands_print_disk_error("Failed to read file", file_name, nullptr, status);
        return false;
    }

    const uint8_t *bytes = data;
    if (!text_file_is_plain(data, size)) {
        printer_printf("File contains binary data.\n");
    }
    else {
        for (uint64_t i = 0; i < size; i++) {
            if (bytes[i] == '\r' && i + 1 < size && bytes[i + 1] == '\n') {
                continue;
            }
            if (bytes[i] == '\n' || (bytes[i] >= ' ' && bytes[i] <= '~')) {
                printer_put_char((char)bytes[i]);
            }
            else {
                printer_put_char('?');
            }
        }
        if (size > 0 && bytes[size - 1] != '\n') {
            printer_put_char('\n');
        }
    }
    if (data != nullptr && !memory_free_heaped(&memory_loader, data)) {
        printer_printf("Failed to release file buffer.\n");
    }
    return false;
}


static bool commands_edit(const command_argument *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], file_name)) {
        return false;
    }
    editor_open(file_name);
    return false;
}


static bool commands_touch(const command_argument *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], file_name)) {
        return false;
    }
    const EFI_STATUS status = disk_file_create_empty(file_name);
    if (EFI_ERROR(status)) {
        commands_print_disk_error("Failed to create file", file_name, nullptr, status);
    }
    return false;
}


static bool commands_cp(const command_argument *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], source) || !commands_file_name(&args[1], destination)) {
        return false;
    }
    const EFI_STATUS status = disk_file_copy(source, destination);
    if (EFI_ERROR(status)) {
        commands_print_disk_error("Failed to copy file", source, destination, status);
    }
    return false;
}


static bool commands_mv(const command_argument *args) {
    char16_t source[DISK_FILE_NAME_CAPACITY];
    char16_t destination[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], source) || !commands_file_name(&args[1], destination)) {
        return false;
    }
    const EFI_STATUS status = disk_file_rename(source, destination);
    if (EFI_ERROR(status)) {
        commands_print_disk_error("Failed to move file", source, destination, status);
    }
    return false;
}


static bool commands_rm(const command_argument *args) {
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    if (!commands_file_name(&args[0], file_name)) {
        return false;
    }
    const EFI_STATUS status = disk_file_delete(file_name);
    if (status != EFI_SUCCESS) {
        commands_print_disk_error("Failed to delete file", file_name, nullptr, status);
    }
    return false;
}


static bool commands_poweroff(const command_argument *args) {
    if (!power_off()) {
        printer_printf("Failed to power off.\n");
    }
    return false;
}


static bool commands_reboot(const command_argument *args) {
    if (!power_reboot()) {
        printer_printf("Failed to reboot.\n");
    }
    return false;
}


static bool commands_load(const command_argument *args) {
    return true;
}


static bool commands_word_equals(const command_argument *word, const char *name) {
    if (word->size != strlen(name)) {
        return false;
    }
    for (uint64_t i = 0; i < word->size; i++) {
        if (to_lower(word->data[i]) != to_lower(name[i])) {
            return false;
        }
    }
    return true;
}
static bool commands_file_name(const command_argument *argument, char16_t *file_name) {
    if (argument->size >= DISK_FILE_NAME_CAPACITY) {
        printer_printf("File name is too long.\n");
        return false;
    }
    for (uint64_t i = 0; i < argument->size; i++) {
        const uint8_t c = (uint8_t)argument->data[i];
        if (c > 127) {
            printer_printf("File name must be ASCII.\n");
            return false;
        }
        file_name[i] = (char16_t)c;
    }
    file_name[argument->size] = u'\0';
    return true;
}
static const char* commands_disk_error_message(const EFI_STATUS status) {
    switch (status) {
        case EFI_NOT_FOUND:
            return "File not found";
        case EFI_UNSUPPORTED:
            return "Not a regular file";
        case EFI_INVALID_PARAMETER:
            return "Invalid file name";
        case EFI_ACCESS_DENIED:
            return "Access denied";
        case EFI_WRITE_PROTECTED:
            return "Disk is write-protected";
        case EFI_OUT_OF_RESOURCES:
            return "Out of memory";
        case EFI_VOLUME_FULL:
            return "Disk is full";
        case EFI_NOT_STARTED:
            return "Disk is unavailable";
        case EFI_BUFFER_TOO_SMALL:
            return "File changed while being read";
        case EFI_DEVICE_ERROR:
            return "Disk I/O error";
        case EFI_VOLUME_CORRUPTED:
            return "Filesystem data is corrupted";
        case EFI_WARN_DELETE_FAILURE:
            return "Firmware could not delete the file";
        default:
            return nullptr;
    }
}
static void commands_print_disk_error(const char *action, const char16_t *source, const char16_t *destination, const EFI_STATUS status) {
    const char *message = commands_disk_error_message(status);
    if (message) {
        printer_printf("%s", message);
    }
    else {
        printer_printf("%s, status=0x%llX", action, (unsigned long long)status);
    }
    if (source) {
        printer_printf(": ");
        printer_printw(source);
    }
    if (destination) {
        printer_printf(" -> ");
        printer_printw(destination);
    }
    printer_put_char('\n');
}
static bool commands_ls_file(const EFI_FILE_INFO *file_info, void *user) {
    printer_printw(file_info->FileName);
    if (file_info->Attribute & EFI_FILE_DIRECTORY) {
        printer_put_char('\\');
    }
    printer_put_char('\n');
    return true;
}
