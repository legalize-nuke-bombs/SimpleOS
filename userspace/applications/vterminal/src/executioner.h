#pragma once

#include "printer.h"
#include <kernel/task_representation.h>

typedef enum {
    executioner_stream_stdout,
    executioner_stream_stderr
} executioner_stream;

typedef struct {
    printer *printer;
    uint64_t stdout_fd;
    uint64_t stderr_fd;
    uint64_t pid;
} executioner;

void executioner_create(executioner *this, printer *printer);
void executioner_destroy(executioner *this);

bool executioner_start(executioner *this, const char *command);
bool executioner_active(const executioner *this);
bool executioner_finished(const executioner *this, task_representation *representation);
void executioner_finish(executioner *this);
int64_t executioner_read(const executioner *this, executioner_stream stream, uint64_t size, char *buffer);
