#include "executioner.h"
#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARGS 64
#define PIPE_MAX_SIZE (4 * 1024)

static int executioner_parse_args(char *cmd, char **argv, int max_args);
static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size);
static void executioner_print_task_execute_error(const executioner *this, task_execute_error error);
static void executioner_close_fd(uint64_t *fd);

void executioner_create(executioner *this, printer *printer) {
    this->printer = printer;
    this->stdout_fd = FD_INVALID;
    this->stderr_fd = FD_INVALID;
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

    const file_mode pipe_mode = {
        .access = file_access_read_write,
        .existence = file_must_be_new,
        .handle = {
            .has_max_size = true,
            .max_size = PIPE_MAX_SIZE,
        },
    };
    const uint64_t stdout_fd = state.api->file_open("B:/tmp", pipe_mode);
    if (stdout_fd == FD_INVALID) {
        printer_println(this->printer, "Failed to open the stdout pipe");
        free(data);
        free(cmd_copy);
        return false;
    }
    const uint64_t stderr_fd = state.api->file_open("B:/tmp", pipe_mode);
    if (stderr_fd == FD_INVALID) {
        state.api->file_close(stdout_fd);
        printer_println(this->printer, "Failed to open the stderr pipe");
        free(data);
        free(cmd_copy);
        return false;
    }

    const task_execute_result result = state.api->execute(argv[0], data, data_size, false, stdout_fd, stderr_fd, (uint64_t)(argc - 1), (const char **)(argv + 1));
    free(data);
    free(cmd_copy);
    if (!result.ok) {
        state.api->file_close(stderr_fd);
        state.api->file_close(stdout_fd);
        executioner_print_task_execute_error(this, result.error);
        return false;
    }

    this->stdout_fd = stdout_fd;
    this->stderr_fd = stderr_fd;
    this->pid = result.pid;
    return true;
}
bool executioner_active(const executioner *this) {
    return this != NULL && this->stdout_fd != FD_INVALID;
}
bool executioner_finished(const executioner *this, child_exit *exit) {
    if (!executioner_active(this) || exit == NULL) {
        return false;
    }
    return state.api->take_specific_child_exit(this->pid, exit) == child_exit_taken;
}
void executioner_finish(executioner *this) {
    executioner_close_fd(&this->stderr_fd);
    executioner_close_fd(&this->stdout_fd);
    this->pid = 0;
}
int64_t executioner_read(const executioner *this, const executioner_stream stream, const uint64_t size, char *buffer) {
    if (!executioner_active(this)) {
        return -1;
    }

    switch (stream) {
        case executioner_stream_stdout:
            return state.api->file_read(this->stdout_fd, size, buffer);
        case executioner_stream_stderr:
            return state.api->file_read(this->stderr_fd, size, buffer);
    }
    return -1;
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
            printer_println(this->printer, "Invalid stdout file");
            break;
        case task_execute_error_invalid_stderr:
            printer_println(this->printer, "Invalid stderr file");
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

static void executioner_close_fd(uint64_t *fd) {
    if (*fd != FD_INVALID) {
        state.api->file_close(*fd);
        *fd = FD_INVALID;
    }
}
