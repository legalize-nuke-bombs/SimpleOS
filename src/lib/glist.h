//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_LIST_H
#define SIMPLEOS_LIST_H

#include "types.h"

struct glist {
    void **data;
    uint64_t capacity;
    uint64_t count;
};

struct glist glist_create();
void glist_destroy(const struct glist *this);

bool glist_add(struct glist *this, void *element);
bool glist_set(const struct glist *this, uint64_t index, void *element);
bool glist_set_front(const struct glist *this, void *element);
bool glist_set_back(const struct glist *this, void *element);

void* glist_get(const struct glist *this, uint64_t index);
void* glist_front(const struct glist *this);
void* glist_back(const struct glist *this);

uint64_t glist_capacity(const struct glist *this);
uint64_t glist_count(const struct glist *this);
bool glist_empty(const struct glist *this);

void glist_clear(struct glist *this);
void glist_pop_back(struct glist *this);


#endif //SIMPLEOS_LIST_H
