#include "process.h"
#include <kernel/fs/file_error.h>
#include <kernel/fs/file_descriptor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>


#define PROCESS_INPUT_CAPACITY 1024
#define PROCESS_PIPE_CAPACITY (64 * 1024)
#define PROCESS_OUTPUT_BATCH 16
#define PROCESS_COLOR_STDOUT 0xFFFFFFFF
#define PROCESS_COLOR_STDERR 0xFFFF5555


struct process {
    printer *printer;
    uint64_t pid;
    int exit_code;
    bool exit_taken;

    uint64_t stdin_fd;
    uint64_t stdout_fd;
    uint64_t stderr_fd;

    char input[PROCESS_INPUT_CAPACITY];
    uint64_t input_size;
    uint64_t input_offset;
};


static bool process_active(const process *this);
static void process_finish(process *this);
static bool process_read_file(const char *path, char **out_data, uint64_t *out_size);
static bool process_create_channel(uint64_t *writer, uint64_t *reader);
static bool process_pump_input(process *this, bool *progress);
static bool process_pump_output(process *this, uint64_t *fd, uint32_t color, bool *progress);
static void process_print_execute_error(const process *this, task_execute_error error);


process *process_create(printer *printer) {
    process *this = calloc(1, sizeof(process));
    if (this != nullptr) {
        this->printer = printer;
        this->stdin_fd = FD_INVALID;
        this->stdout_fd = FD_INVALID;
        this->stderr_fd = FD_INVALID;
    }
    return this;
}
void process_destroy(process *this) {
    if (this == nullptr) {
        return;
    }
    process_finish(this);
    free(this);
}


bool process_start(process *this, const char *path) {
    if (process_active(this) || path == nullptr) {
        return false;
    }

    char *data;
    uint64_t data_size;
    if (!process_read_file(path, &data, &data_size)) {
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
    if (!process_create_channel(&input_writer, &input_reader) ||
        !process_create_channel(&output_writer, &output_reader) ||
        !process_create_channel(&error_writer, &error_reader)) {
        printer_println(this->printer, "failed to create process pipes");
        goto done;
    }

    const uint64_t stdio[3] = {input_reader, output_writer, error_writer};
    const task_execute_result executed = state.api->execute(path, data, data_size, false, stdio, 0, nullptr);
    if (!executed.ok) {
        process_print_execute_error(this, executed.error);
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
bool process_can_accept_input(const process *this) {
    return this->stdin_fd == FD_INVALID || this->input_size == 0;
}
bool process_queue_input(process *this, const char *line) {
    if (this->stdin_fd == FD_INVALID) {
        return true;
    }
    if (line == nullptr || this->input_size) {
        return false;
    }

    const uint64_t size = strlen(line);
    if (size >= PROCESS_INPUT_CAPACITY) {
        return false;
    }
    memcpy(this->input, line, size);
    this->input[size] = '\n';
    this->input_size = size + 1;
    this->input_offset = 0;
    return true;
}
bool process_pump(process *this, bool *progress) {
    return process_pump_input(this, progress) &&
        process_pump_output(this, &this->stdout_fd, PROCESS_COLOR_STDOUT, progress) &&
        process_pump_output(this, &this->stderr_fd, PROCESS_COLOR_STDERR, progress);
}
bool process_finished(process *this, int *exit_code) {
    if (!this->exit_taken) {
        if (this->pid == 0) {
            return false;
        }

        int status;
        const pid_t waited = waitpid((pid_t)this->pid, &status, WNOHANG);
        if (waited != (pid_t)this->pid || !WIFEXITED(status)) {
            return false;
        }
        this->exit_code = WEXITSTATUS(status);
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
    if (exit_code) {
        *exit_code = this->exit_code;
    }
    return true;
}


static bool process_active(const process *this) {
    return this->pid || this->stdin_fd != FD_INVALID || this->stdout_fd != FD_INVALID || this->stderr_fd != FD_INVALID || this->input_size;
}
static void process_finish(process *this) {
    if (this->stdin_fd != FD_INVALID) {
        state.api->file_close(this->stdin_fd);
    }
    if (this->stdout_fd != FD_INVALID) {
        state.api->file_close(this->stdout_fd);
    }
    if (this->stderr_fd != FD_INVALID) {
        state.api->file_close(this->stderr_fd);
    }
    this->pid = 0;
    this->exit_taken = false;
    this->stdin_fd = FD_INVALID;
    this->stdout_fd = FD_INVALID;
    this->stderr_fd = FD_INVALID;
    this->input_size = 0;
    this->input_offset = 0;
}
static bool process_read_file(const char *path, char **out_data, uint64_t *out_size) {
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
static bool process_create_channel(uint64_t *writer, uint64_t *reader) {
    const int64_t created = state.api->pipe_create(PROCESS_PIPE_CAPACITY, 0);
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
static bool process_pump_input(process *this, bool *progress) {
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
static bool process_pump_output(process *this, uint64_t *fd, const uint32_t color, bool *progress) {
    if (*fd == FD_INVALID) {
        return true;
    }

    char buffer[256];
    for (uint64_t i = 0; i < PROCESS_OUTPUT_BATCH; i++) {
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
static void process_print_execute_error(const process *this, const task_execute_error error) {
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
