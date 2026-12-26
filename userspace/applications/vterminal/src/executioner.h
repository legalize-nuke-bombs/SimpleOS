#pragma once

#include "printer.h"

typedef struct {
    printer *printer;
    int stdout_fd;
} executioner;

void executioner_create(executioner *this, printer *printer);
void executioner_destroy(executioner *this);

bool executioner_start(executioner *this, const char *command);
bool executioner_active(const executioner *this);
int64_t executioner_read_stdout(executioner *this, uint64_t size, char *buffer);
