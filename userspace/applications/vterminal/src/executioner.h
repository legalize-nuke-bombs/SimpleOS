#pragma once

#include <simple_runtime.h>
#include "console.h"
#include "printer.h"


typedef struct executioner {
    printer *printer;
    uint64_t pid;
    child_exit exit;
    bool exit_taken;

    uint64_t stdin_fd;
    uint64_t stdout_fd;
    uint64_t stderr_fd;

    char input[EXECUTIONER_INPUT_CAPACITY];
    uint64_t input_size;
    uint64_t input_offset;
} executioner;


void executioner_create(executioner *this, printer *printer);
void executioner_destroy(executioner *this);
void executioner_finish(executioner *this);

bool executioner_active(const executioner *this);
bool executioner_start(executioner *this, const char *command);
bool executioner_can_accept_input(const executioner *this);
bool executioner_queue_input(executioner *this, const char *line);
bool executioner_pump(executioner *this, bool *progress);
bool executioner_finished(executioner *this, child_exit *exit);
