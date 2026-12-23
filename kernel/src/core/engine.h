//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_ENGINE_H
#define SIMPLEOS_ENGINE_H

#include <shared/types.h>

struct engine_boot_context;

void engine_create(struct engine_boot_context *context);
void engine_destroy();

void engine_start();
void engine_stop();

struct engine_boot_context* engine_get_boot_context();

bool engine_is_running();

void engine_mark_stop(uint32_t reset_type);

#endif //SIMPLEOS_ENGINE_H
