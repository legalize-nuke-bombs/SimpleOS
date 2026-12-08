//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_PROCESS_STATE_H
#define SIMPLEOS_VM_PROCESS_STATE_H

#include "../../../../lib/types.h"

#include "../vm_error.h"
#include "../compiler/vm_compile_error.h"
#include "../commands/vm_runtime_error.h"

#define VM_PROCESS_STATE_DETAILS_MAX_LEN 128

enum vm_process_status {
    vm_process_status_vm_error,
    vm_process_status_compile_error,
    vm_process_status_running,
    vm_process_status_killed,
    vm_process_status_runtime_error,
    vm_process_status_finished
};

struct vm_process_state {
    enum vm_process_status status;
    union {
        uint64_t exit_code;
        enum vm_error vm_error;
        enum vm_compile_error compile_error;
        enum vm_runtime_error runtime_error;
    };
    char details[VM_PROCESS_STATE_DETAILS_MAX_LEN];
};


#endif //SIMPLEOS_VM_PROCESS_STATE_H
