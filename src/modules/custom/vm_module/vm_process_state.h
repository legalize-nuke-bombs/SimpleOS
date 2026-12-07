//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_PROCESS_STATE_H
#define SIMPLEOS_VM_PROCESS_STATE_H

#include "../../../lib/types.h"

enum vm_process_status {
    vm_process_status_vm_error,
    vm_process_status_compiling,
    vm_process_status_compile_error,
    vm_process_status_running,
    vm_process_status_killed,
    vm_process_status_finished
};

enum vm_error {
    vm_error_insufficient_memory
};

enum vm_compile_error {
    vm_compile_error_unknown_command
};

struct vm_process_state {
    enum vm_process_status status;
    union {
        uint64_t exit_code;
        enum vm_error vm_error;
        enum vm_compile_error vm_compile_error;
    };
    char details[128];
};


#endif //SIMPLEOS_VM_PROCESS_STATE_H
