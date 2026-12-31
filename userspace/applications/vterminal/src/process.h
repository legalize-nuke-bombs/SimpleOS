#pragma once

#include <simple_runtime.h>
#include "printer.h"


typedef struct process process;

process *process_create(printer *printer);
void process_destroy(process *this);

bool process_start(process *this, const char *path);
bool process_can_accept_input(const process *this);
bool process_queue_input(process *this, const char *line);
bool process_pump(process *this, bool *progress);
bool process_finished(process *this, child_exit *exit);
