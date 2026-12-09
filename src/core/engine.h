//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_ENGINE_H
#define SIMPLEOS_ENGINE_H

struct engine_context;

void engine_create(struct engine_context *context);
void engine_destroy();

void engine_start();

struct engine_context* engine_get_context();
bool engine_is_booted();

void engine_stop();

#endif //SIMPLEOS_ENGINE_H
