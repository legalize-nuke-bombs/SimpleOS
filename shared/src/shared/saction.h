//
// Created by nikita on 06.12.2026.
//

#pragma once

#include "types.h"

#define SACTION_SIZE 8

struct saction_method {
    void *listener;
    void (*callback)(void *listener, void *context);
};

struct saction {
    struct saction_method methods[SACTION_SIZE];
    uint16_t methods_count;
    bool invoking;
};

void saction_create(struct saction *this);
void saction_destroy(struct saction *this);

void saction_invoke(struct saction *this, void *context);

bool saction_try_subscribe(struct saction *this, void *listener, void (*callback)(void *listener, void *context));
bool saction_unsubscribe(struct saction *this, void *listener);

uint16_t saction_subscribers_count(const struct saction *this);
bool saction_has_subscribers(const struct saction *this);
