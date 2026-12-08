//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_ENGINE_H
#define SIMPLEOS_ENGINE_H

struct engine_context;

void engine_create(struct engine_context *context);
void engine_destroy();

void engine_run();

struct engine_context* engine_get_context();

void engine_halt();

#endif //SIMPLEOS_ENGINE_H
