//
// Created by nikita on 24.12.2026.
//

#ifndef SIMPLEOS_EVENT_CHILD_DONE_H
#define SIMPLEOS_EVENT_CHILD_DONE_H

#include <shared/types.h>

typedef struct {
    uint64_t pid;
    int64_t exit_code;
} event_child_done;

#endif //SIMPLEOS_EVENT_CHILD_DONE_H
