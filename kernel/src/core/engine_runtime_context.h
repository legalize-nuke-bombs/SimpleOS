//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_ENGINE_RUNTIME_CONTEXT_H
#define SIMPLEOS_ENGINE_RUNTIME_CONTEXT_H

#include <boot_info.h>

struct engine_runtime_context {
    const boot_memory_map *memory_map;
};

#endif
