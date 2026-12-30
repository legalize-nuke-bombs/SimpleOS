#include "executioner.h"
#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARGS 64
#define EXECUTIONER_PORT_CAPACITY (64 * 1024)

static int executioner_parse_args(char *cmd, char **argv, int max_args);
static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size);
static void executioner_print_task_execute_error(const executioner *this, task_execute_error error);

void executioner_create(executioner *this, printer *printer) {
    this->printer = printer;
    this->pid = 0;
}
void executioner_destroy(executioner *this) {
    executioner_finish(this);
}

bool executioner_start(executioner *this, const char *command) {
    if (executioner_active(this)) {
        return false;
    }
    if (command == NULL) {
        printer_println(this->printer, "Passed command is NULL");
        return false;
    }

    char *cmd_copy = strdup(command);
    if (cmd_copy == NULL) {
        printer_println(this->printer, "Out of memory");
        return false;
    }

    char *argv[MAX_ARGS];
    const int argc = executioner_parse_args(cmd_copy, argv, MAX_ARGS);
    if (argc == 0) {
        free(cmd_copy);
        return false;
    }

    char *data;
    uint64_t data_size;
    if (!executioner_read_file(argv[0], &data, &data_size)) {
        printer_println(this->printer, "Failed to read the file");
        free(cmd_copy);
        return false;
    }

    if (!state.api->port_create(EXECUTIONER_PORT_CAPACITY)) {
        printer_println(this->printer, "Failed to create the output port");
        free(data);
        free(cmd_copy);
        return false;
    }
    const task_execute_result result = state.api->execute(argv[0], data, data_size, false, state.pid, state.pid, (uint64_t)(argc - 1), (const char **)(argv + 1));
    free(data);
    free(cmd_copy);
    if (!result.ok) {
        state.api->port_destroy();
        executioner_print_task_execute_error(this, result.error);
        return false;
    }

    this->pid = result.pid;
    return true;
}
bool executioner_active(const executioner *this) {
    return this != NULL && this->pid;
}
bool executioner_finished(const executioner *this, child_exit *exit) {
    if (!executioner_active(this) || exit == NULL) {
        return false;
    }
    return state.api->take_specific_child_exit(this->pid, exit) == child_exit_taken;
}
void executioner_finish(executioner *this) {
    if (executioner_active(this)) {
        state.api->port_destroy();
    }
    this->pid = 0;
}
port_receive_result executioner_read(const executioner *this, void *buffer, const uint64_t capacity, port_message_info *info) {
    if (!executioner_active(this)) {
        return port_receive_no_port;
    }
    return state.api->port_receive(buffer, capacity, info);
}

static int executioner_parse_args(char *cmd, char **argv, const int max_args) {
    int argc = 0;
    char *token = strtok(cmd, " \t");
    while (token != NULL && argc < max_args - 1) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }
    argv[argc] = NULL;
    return argc;
}

static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size) {
    if (path == NULL || out_data == NULL || out_size == NULL) {
        return false;
    }

    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }

    const int64_t size = ftell(f);
    if (size < 0) {
        fclose(f);
        return false;
    }
    rewind(f);

    char *buffer = malloc((uint64_t)size + 1);
    if (buffer == NULL) {
        fclose(f);
        return false;
    }

    const uint64_t read_bytes = fread(buffer, 1, (uint64_t)size, f);
    fclose(f);
    if (read_bytes != (uint64_t)size) {
        free(buffer);
        return false;
    }

    buffer[size] = '\0';
    *out_data = buffer;
    *out_size = (uint64_t)size;
    return true;
}

static void executioner_print_task_execute_error(const executioner *this, const task_execute_error error) {
    switch (error) {
        case task_execute_error_untrusted:
            printer_println(this->printer, "Task is untrusted");
            break;
        case task_execute_error_unsupported_image:
            printer_println(this->printer, "Unsupported executable image");
            break;
        case task_execute_error_invalid_image:
            printer_println(this->printer, "Invalid executable image");
            break;
        case task_execute_error_memory_error:
            printer_println(this->printer, "Not enough memory to execute the file");
            break;
        case task_execute_error_invalid_stdout:
            printer_println(this->printer, "Invalid stdout port");
            break;
        case task_execute_error_invalid_stderr:
            printer_println(this->printer, "Invalid stderr port");
            break;
        case task_execute_error_invalid_argument:
            printer_println(this->printer, "Invalid task arguments");
            break;
        case task_execute_error_pid_exhausted:
            printer_println(this->printer, "Task identifiers exhausted");
            break;
        case task_execute_error_invalid_parent:
            printer_println(this->printer, "Invalid parent task");
            break;
    }
}
