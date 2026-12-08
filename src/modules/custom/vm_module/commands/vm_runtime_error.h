//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_VM_RUNTIME_ERROR_H
#define SIMPLEOS_VM_RUNTIME_ERROR_H

enum vm_runtime_error {
    vm_runtime_error_stack_overflow,
    vm_runtime_error_stack_corruption,
    vm_runtime_error_insufficient_memory
};

#endif //SIMPLEOS_VM_RUNTIME_ERROR_H
