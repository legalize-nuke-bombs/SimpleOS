//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_STATE_H
#define SIMPLEOS_CONSOLE_STATE_H

enum console_status {
    console_status_input,
    console_status_execution
};

struct console_state {
    enum console_status status;
};

#endif //SIMPLEOS_CONSOLE_STATE_H
