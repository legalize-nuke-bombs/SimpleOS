//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_COMPILER_H
#define SIMPLEOS_VM_COMPILER_H

#include "vm_calls.h"
#include "vm_compile_error.h"

#define VM_COMPILER_OUTPUT_ERROR_MAX_DETAILS_LEN 256

struct vm_compiler_output {
    bool ok;
    union {
        struct {
            vm_calls calls;
        } program;
        struct {
            enum vm_compile_error code;
            char details[VM_COMPILER_OUTPUT_ERROR_MAX_DETAILS_LEN];
        } error;
    };
};

void vm_compiler_create();
void vm_compiler_destroy();

struct vm_compiler_output vm_compiler_compile(const char* text);

#endif //SIMPLEOS_VM_COMPILER_H
