//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_ENGINE_H
#define SIMPLEOS_ENGINE_H

struct engine_boot_context;

void engine_create(struct engine_boot_context *context);
void engine_destroy();

void engine_start();
void engine_stop();

struct engine_boot_context* engine_get_boot_context();
struct engine_runtime_context* engine_get_runtime_context();

void engine_mark_stop();

#endif //SIMPLEOS_ENGINE_H
