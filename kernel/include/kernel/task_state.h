//
// Created by nikita on 19.12.2026.
//

#pragma once

#include <shared/types.h>

enum task_state {
    task_state_created,
    task_state_interrupted,
    task_state_running,
    task_state_sleeping,
    task_state_finished,
};

static inline bool task_state_is_finished(const enum task_state state) {
    return state == task_state_finished;
}
