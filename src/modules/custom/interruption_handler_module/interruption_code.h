//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_INTERRUPTION_CODE_H
#define SIMPLEOS_INTERRUPTION_CODE_H

#define INTERRUPTION_CODES_NUM 256

enum interruption_code {
    interruption_code_divide_error = 0,
    interruption_code_debug_exception = 1,
    interruption_code_interrupt = 2,
    interruption_code_breakpoint = 3
};

extern const char* interruption_code_names[INTERRUPTION_CODES_NUM];

#endif //SIMPLEOS_INTERRUPTION_CODE_H
