#include "executioner.h"
#include <kernel/fs/file_error.h>
#include <kernel/fs/file_descriptor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define EXECUTIONER_MAX_ARGS 64
#define EXECUTIONER_PIPE_CAPACITY (64 * 1024)
#define EXECUTIONER_OUTPUT_BATCH 16
#define EXECUTIONER_COLOR_STDOUT 0xFFFFFFFF
#define EXECUTIONER_COLOR_STDERR 0xFFFF5555


static int executioner_parse_args(char *command, char **argv, int max_args);
static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size);
static bool executioner_create_channel(uint64_t *writer, uint64_t *reader);
static bool executioner_pump_input(executioner *this, bool *progress);
static bool executioner_pump_output(executioner *this, uint64_t *fd, uint32_t color, bool *progress);
static void executioner_print_execute_error(executioner *this, task_execute_error error);


void executioner_create(executioner *this, printer *printer) {
    *this = (executioner){
        .printer = printer,
        .stdin_fd = FD_INVALID,
        .stdout_fd = FD_INVALID,
        .stderr_fd = FD_INVALID,
    };
}
void executioner_destroy(executioner *this) {
    executioner_finish(this);
}
void executioner_finish(executioner *this) {
    if (this->stdin_fd != FD_INVALID) {
        state.api->file_close(this->stdin_fd);
    }
    if (this->stdout_fd != FD_INVALID) {
        state.api->file_close(this->stdout_fd);
    }
    if (this->stderr_fd != FD_INVALID) {
        state.api->file_close(this->stderr_fd);
    }
    printer *printer = this->printer;
    executioner_create(this, printer);
}


bool executioner_active(const executioner *this) {
    return this->pid || this->stdin_fd != FD_INVALID || this->stdout_fd != FD_INVALID || this->stderr_fd != FD_INVALID || this->input_size;
}
bool executioner_start(executioner *this, const char *command) {
    if (executioner_active(this) || command == nullptr) {
        return false;
    }

    char *copy = strdup(command);
    if (copy == nullptr) {
        printer_println(this->printer, "out of memory");
        printer_flush(this->printer);
        return false;
    }
    char *argv[EXECUTIONER_MAX_ARGS];
    const int argc = executioner_parse_args(copy, argv, EXECUTIONER_MAX_ARGS);
    if (argc == 0) {
        free(copy);
        return true;
    }
    if (argc < 0) {
        free(copy);
        printer_println(this->printer, "too many arguments");
        printer_flush(this->printer);
        return false;
    }

    char *data;
    uint64_t data_size;
    if (!executioner_read_file(argv[0], &data, &data_size)) {
        free(copy);
        printer_println(this->printer, "failed to read executable");
        printer_flush(this->printer);
        return false;
    }

    uint64_t input_writer = FD_INVALID;
    uint64_t input_reader = FD_INVALID;
    uint64_t output_writer = FD_INVALID;
    uint64_t output_reader = FD_INVALID;
    uint64_t error_writer = FD_INVALID;
    uint64_t error_reader = FD_INVALID;
    bool result = false;
    if (!executioner_create_channel(&input_writer, &input_reader) ||
        !executioner_create_channel(&output_writer, &output_reader) ||
        !executioner_create_channel(&error_writer, &error_reader)) {
        printer_println(this->printer, "failed to create process pipes");
        goto done;
    }

    const uint64_t stdio[3] = {input_reader, output_writer, error_writer};
    const task_execute_result executed = state.api->execute(argv[0], data, data_size, false, stdio, (uint64_t)(argc - 1), (const char **)(argv + 1));
    if (!executed.ok) {
        executioner_print_execute_error(this, executed.error);
        goto done;
    }

    this->pid = executed.pid;
    this->exit_taken = false;
    this->stdin_fd = input_writer;
    this->stdout_fd = output_reader;
    this->stderr_fd = error_reader;
    input_writer = FD_INVALID;
    output_reader = FD_INVALID;
    error_reader = FD_INVALID;
    result = true;

done:
    free(data);
    free(copy);
    if (input_reader != FD_INVALID) state.api->file_close(input_reader);
    if (output_writer != FD_INVALID) state.api->file_close(output_writer);
    if (error_writer != FD_INVALID) state.api->file_close(error_writer);
    if (input_writer != FD_INVALID) state.api->file_close(input_writer);
    if (output_reader != FD_INVALID) state.api->file_close(output_reader);
    if (error_reader != FD_INVALID) state.api->file_close(error_reader);
    if (!result) {
        printer_flush(this->printer);
    }
    return result;
}

bool executioner_can_accept_input(const executioner *this) {
    return this->stdin_fd == FD_INVALID || this->input_size == 0;
}
bool executioner_queue_input(executioner *this, const char *line) {
    if (this->stdin_fd == FD_INVALID) {
        return true;
    }
    if (line == nullptr || this->input_size) {
        return false;
    }

    const uint64_t size = strlen(line);
    if (size >= EXECUTIONER_INPUT_CAPACITY) {
        return false;
    }
    memcpy(this->input, line, size);
    this->input[size] = '\n';
    this->input_size = size + 1;
    this->input_offset = 0;
    return true;
}
bool executioner_pump(executioner *this, bool *progress) {
    return executioner_pump_input(this, progress) &&
        executioner_pump_output(this, &this->stdout_fd, EXECUTIONER_COLOR_STDOUT, progress) &&
        executioner_pump_output(this, &this->stderr_fd, EXECUTIONER_COLOR_STDERR, progress);
}
bool executioner_finished(executioner *this, child_exit *exit) {
    if (!this->exit_taken) {
        if (this->pid == 0 || state.api->take_specific_child_exit(this->pid, &this->exit) != child_exit_taken) {
            return false;
        }
        this->exit_taken = true;
        if (this->stdin_fd != FD_INVALID) {
            state.api->file_close(this->stdin_fd);
            this->stdin_fd = FD_INVALID;
        }
        this->input_size = 0;
        this->input_offset = 0;
    }
    if (this->stdout_fd != FD_INVALID || this->stderr_fd != FD_INVALID) {
        return false;
    }
    if (exit) {
        *exit = this->exit;
    }
    return true;
}


static int executioner_parse_args(char *command, char **argv, const int max_args) {
    int argc = 0;
    char *save = nullptr;
    char *token = strtok_r(command, " \t\r", &save);
    while (token != nullptr && argc < max_args - 1) {
        argv[argc++] = token;
        token = strtok_r(nullptr, " \t\r", &save);
    }
    if (token != nullptr) {
        return -1;
    }
    argv[argc] = nullptr;
    return argc;
}
static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size) {
    if (path == nullptr || out_data == nullptr || out_size == nullptr) {
        return false;
    }
    FILE *file = fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    const int64_t signed_size = ftell(file);
    if (signed_size < 0) {
        fclose(file);
        return false;
    }
    rewind(file);

    const uint64_t size = (uint64_t)signed_size;
    char *data = malloc(size + 1);
    if (data == nullptr) {
        fclose(file);
        return false;
    }
    const uint64_t read = fread(data, 1, size, file);
    fclose(file);
    if (read != size) {
        free(data);
        return false;
    }
    data[size] = 0;
    *out_data = data;
    *out_size = size;
    return true;
}
static bool executioner_create_channel(uint64_t *writer, uint64_t *reader) {
    const int64_t created = state.api->pipe_create(EXECUTIONER_PIPE_CAPACITY, 0);
    if (created < 0) {
        return false;
    }
    const int64_t opened = state.api->pipe_open((uint64_t)created, file_access_read_only);
    if (opened < 0) {
        state.api->file_close((uint64_t)created);
        return false;
    }
    *writer = (uint64_t)created;
    *reader = (uint64_t)opened;
    return true;
}
static bool executioner_pump_input(executioner *this, bool *progress) {
    if (this->stdin_fd == FD_INVALID || this->input_size == this->input_offset) {
        return true;
    }

    const uint64_t remaining = this->input_size - this->input_offset;
    const int64_t written = state.api->file_write(this->stdin_fd, remaining, this->input + this->input_offset);
    if (written == file_error_would_block) {
        return true;
    }
    if (written == file_error_broken_pipe) {
        state.api->file_close(this->stdin_fd);
        this->stdin_fd = FD_INVALID;
        this->input_size = 0;
        this->input_offset = 0;
        *progress = true;
        return true;
    }
    if (written < 0 || written > (int64_t)remaining) {
        return false;
    }
    if (written) {
        this->input_offset += (uint64_t)written;
        if (this->input_offset == this->input_size) {
            this->input_size = 0;
            this->input_offset = 0;
        }
        *progress = true;
    }
    return true;
}
static bool executioner_pump_output(executioner *this, uint64_t *fd, const uint32_t color, bool *progress) {
    if (*fd == FD_INVALID) {
        return true;
    }

    char buffer[256];
    for (uint64_t i = 0; i < EXECUTIONER_OUTPUT_BATCH; i++) {
        const int64_t read = state.api->file_read(*fd, sizeof(buffer), buffer);
        if (read == file_error_would_block) {
            return true;
        }
        if (read == 0) {
            state.api->file_close(*fd);
            *fd = FD_INVALID;
            *progress = true;
            return true;
        }
        if (read < 0 || read > (int64_t)sizeof(buffer) || !printer_write(this->printer, buffer, (uint64_t)read, color)) {
            return false;
        }
        *progress = true;
    }
    return true;
}
static void executioner_print_execute_error(executioner *this, const task_execute_error error) {
    const char *message = "failed to execute program";
    switch (error) {
        case task_execute_error_untrusted:
            message = "program is untrusted";
            break;
        case task_execute_error_unsupported_image:
            message = "unsupported executable image";
            break;
        case task_execute_error_invalid_image:
            message = "invalid executable image";
            break;
        case task_execute_error_memory_error:
            message = "not enough memory";
            break;
        case task_execute_error_invalid_argument:
            message = "invalid process arguments";
            break;
        case task_execute_error_pid_exhausted:
            message = "process identifiers exhausted";
            break;
        case task_execute_error_invalid_parent:
            message = "invalid parent process";
            break;
        case task_execute_error_invalid_stdio:
            message = "invalid process stdio";
            break;
    }
    printer_println(this->printer, message);
}
