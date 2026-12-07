//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_STATE_H
#define SIMPLEOS_CONSOLE_STATE_H

#define CONSOLE_MAX_INPUT_BUFFER_LEN 256

enum console_status {
    console_status_input,
    console_status_execution
};

struct console_state {
    enum console_status status;
    union {
        struct vm_process* current_process;
        struct {
            char16_t data[CONSOLE_MAX_INPUT_BUFFER_LEN];
            uint16_t len;
        } input_buffer;
    };
};

#endif //SIMPLEOS_CONSOLE_STATE_H
