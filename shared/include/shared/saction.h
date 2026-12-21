//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_SHARED_SACTION_H
#define SIMPLEOS_SHARED_SACTION_H

#include "types.h"

#define SACTION_SIZE 8

struct saction_method {
    void *listener;
    void (*f)(void *listener, void *context);
};

struct saction {
    struct saction_method methods[SACTION_SIZE];
    uint16_t methods_count;
};

void saction_create(struct saction *this);
void saction_destroy(struct saction *this);

void saction_invoke(const struct saction *this, void *context);

bool saction_try_subscribe(struct saction* this, void *listener, void (*f)(void *listener, void *context));
bool saction_unsubscribe(struct saction *this, void *listener);

uint16_t saction_subscribers_count(const struct saction *this);
bool saction_has_subscribers(const struct saction *this);

#endif //SIMPLEOS_SHARED_SACTION_H
