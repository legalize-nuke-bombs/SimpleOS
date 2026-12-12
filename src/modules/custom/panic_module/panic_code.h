//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_PANIC_CODE_H
#define SIMPLEOS_PANIC_CODE_H

#define PANIC_CODES_NUM 4

enum panic_code {
    panic_code_invalid,
    panic_code_unhandled_exception,
    panic_code_memory_error,
    panic_code_random_not_ready
};
extern const char* panic_code_names[];

#endif //SIMPLEOS_PANIC_CODE_H
