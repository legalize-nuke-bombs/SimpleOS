//
// Created by nikita on 23.12.2026.
//

#include "executioner.h"
#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "printer.h"


void executioner_create() {

}
void executioner_destroy() {

}

static bool executioner_read_file(const char* path, char** out_data, uint64_t* out_size);

void executioner_execute(const char *command) {
    if (command == NULL) {
        printer_println("Passed command is NULL");
        return;
    }

    char* data;
    uint64_t data_size;
    if (executioner_read_file(command, &data, &data_size) == false) {
        printer_println("Failed to read the file");
        return;
    }

    const execute_status status = state.api->execute(command, data, data_size, false, 0, 0, NULL);
    free(data);

    switch (status) {
        case execute_status_ok:
            break;
        case execute_status_untrusted:
            printer_println("Task is untrusted");
            break;
        case execute_status_unsupported_image:
            printer_println("Unsupported executable image");
            break;
        case execute_status_invalid_image:
            printer_println("Invalid executable image");
            break;
        case execute_status_memory_error:
            printer_println("Not enough memory to execute the file");
            break;
        case execute_status_invalid_stdout:
            printer_println("Invalid stdout file");
            break;
    }
}


static bool executioner_read_file(const char* path, char** out_data, uint64_t* out_size) {
    if (!path || !out_data) {
        return false;
    }

    FILE* f = fopen(path, "rb");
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

    char* buffer = malloc((uint64_t)size + 1);
    if (!buffer) {
        fclose(f);
        return false;
    }

    const uint64_t read_bytes = fread(buffer, 1, (uint64_t)size, f);
    fclose(f);

    if (read_bytes != (uint64_t)size) {
        free(buffer);
        return false;
    }

    buffer[size] = 0;
    *out_data = buffer;
    if (out_size) {
        *out_size = (uint64_t)size;
    }
    return true;
}