#pragma once

#include "printer.h"
#include <kernel/child_exit.h>
#include <kernel/port.h>

typedef struct {
    printer *printer;
    uint64_t pid;
} executioner;

void executioner_create(executioner *this, printer *printer);
void executioner_destroy(executioner *this);

bool executioner_start(executioner *this, const char *command);
bool executioner_active(const executioner *this);
bool executioner_finished(const executioner *this, child_exit *exit);
void executioner_finish(executioner *this);
port_receive_result executioner_read(const executioner *this, void *buffer, uint64_t capacity, port_message_info *info);
