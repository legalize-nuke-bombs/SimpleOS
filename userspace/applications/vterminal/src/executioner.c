#include "executioner.h"
#include <simple_runtime.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


#define EXECUTIONER_STDOUT_INVALID (-1)
#define EXECUTIONER_PIPE_PATH "B:/stdout"


static bool executioner_read_file(const char *path, char **out_data, uint64_t *out_size);
static void executioner_print_execute_status(executioner *this, execute_status status);


void executioner_create(executioner *this, printer *printer) {
    this->printer = printer;
    this->stdout_fd = EXECUTIONER_STDOUT_INVALID;
}
void executioner_destroy(executioner *this) {
    if (executioner_active(this)) {
        close(this->stdout_fd);
    }
    this->stdout_fd = EXECUTIONER_STDOUT_INVALID;
}

bool executioner_start(executioner *this, const char *command) {
    if (executioner_active(this)) {
        return false;
    }
    if (command == NULL) {
        printer_println(this->printer, "Passed command is NULL");
        return false;
    }

    char *data;
    uint64_t data_size;
    if (!executioner_read_file(command, &data, &data_size)) {
        printer_println(this->printer, "Failed to read the file");
        return false;
    }

    const int stdout_fd = open(EXECUTIONER_PIPE_PATH, O_RDWR | O_CREAT | O_EXCL);
    if (stdout_fd < 0) {
        printer_println(this->printer, "Failed to open the stdout pipe");
        free(data);
        return false;
    }

    const execute_status status = state.api->execute(command, data, data_size, false, (uint64_t)stdout_fd, 0, NULL);
    free(data);
    if (status != execute_status_ok) {
        close(stdout_fd);
        executioner_print_execute_status(this, status);
        return false;
    }

    this->stdout_fd = stdout_fd;
    return true;
}
bool executioner_active(const executioner *this) {
    return this != NULL && this->stdout_fd != EXECUTIONER_STDOUT_INVALID;
}
int64_t executioner_read_stdout(executioner *this, const uint64_t size, char *buffer) {
    if (!executioner_active(this)) {
        return -1;
    }
    return read(this->stdout_fd, buffer, size);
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

static void executioner_print_execute_status(executioner *this, const execute_status status) {
    switch (status) {
        case execute_status_ok:
            break;
        case execute_status_untrusted:
            printer_println(this->printer, "Task is untrusted");
            break;
        case execute_status_unsupported_image:
            printer_println(this->printer, "Unsupported executable image");
            break;
        case execute_status_invalid_image:
            printer_println(this->printer, "Invalid executable image");
            break;
        case execute_status_memory_error:
            printer_println(this->printer, "Not enough memory to execute the file");
            break;
        case execute_status_invalid_stdout:
            printer_println(this->printer, "Invalid stdout file");
            break;
    }
}
