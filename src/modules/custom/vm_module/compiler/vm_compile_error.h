//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_COMPILE_ERROR_H
#define SIMPLEOS_VM_COMPILE_ERROR_H

enum vm_compile_error {
    vm_compile_error_unknown_command,
    vm_compile_error_invalid_imm,
    vm_compile_error_insufficient_memory
};

#endif //SIMPLEOS_VM_COMPILE_ERROR_H
