//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_API_H
#define SIMPLEOS_API_H

#include "../../../lib/types.h"

#define API __attribute__((sysv_abi))

typedef struct {
    bool (*console_book_tab)(uint64_t pid, uint64_t tab) API;
    bool (*console_release_tab)(uint64_t pid, uint64_t tab) API;
    bool (*console_print)(uint64_t pid, uint64_t tab, const char *message, uint32_t color) API;
    bool (*console_flush)(uint64_t pid, uint64_t tab) API;
} api;

#endif //SIMPLEOS_API_H
