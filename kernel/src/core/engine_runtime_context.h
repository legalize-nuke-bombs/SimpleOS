//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_ENGINE_RUNTIME_CONTEXT_H
#define SIMPLEOS_ENGINE_RUNTIME_CONTEXT_H

#include "memory_map.h"

struct engine_runtime_context {
    struct memory_map memory_map;
};

#endif //SIMPLEOS_ENGINE_RUNTIME_CONTEXT_H
