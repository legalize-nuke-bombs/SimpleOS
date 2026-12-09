//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_PANIC_REASON_H
#define SIMPLEOS_PANIC_REASON_H


enum panic_code {
    panic_code_unhandled_exception
};
extern const char* panic_code_names[];

struct panic_reason {
    enum panic_code code;
    const char* details;
};

#endif //SIMPLEOS_PANIC_REASON_H
