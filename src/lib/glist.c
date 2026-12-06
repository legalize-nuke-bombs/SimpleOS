//
// Created by nikita on 06.12.2026.
//

#include "glist.h"
#include "memory.h"


#define GLIST_DEFAULT_CAPACITY 4


static bool glist_grow(struct glist *this);
struct glist glist_create() {
    struct glist this = {
    };
    glist_grow(&this);
    return this;
}
void glist_destroy(const struct glist *this) {
    free(this->data);
}


bool glist_add(struct glist *this, void *element) {
    if (this->data == NULL) {
        return false;
    }
    if (this->count >= this->capacity) {
        if (!glist_grow(this)) {
            return false;
        }
    }
    this->data[this->count] = element;
    this->count++;
    return true;
}
bool glist_set(const struct glist *this, const uint64_t index, void *element) {
    if (index >= this->count) {
        return false;
    }
    this->data[index] = element;
    return true;
}
bool glist_set_front(const struct glist *this, void *element) {
    if (this->count == 0) {
        return false;
    }
    this->data[0] = element;
    return true;
}
bool glist_set_back(const struct glist *this, void *element) {
    if (this->count == 0) {
        return false;
    }
    this->data[this->count - 1] = element;
    return true;
}

void* glist_get(const struct glist *this, const uint64_t index) {
    if (index >= this->count) {
        return NULL;
    }
    return this->data[index];
}
void* glist_front(const struct glist *this) {
    if (this->count == 0) {
        return NULL;
    }
    return this->data[0];
}
void* glist_back(const struct glist *this) {
    if (this->count == 0) {
        return NULL;
    }
    return this->data[this->count - 1];
}

uint64_t glist_capacity(const struct glist *this) {
    return this->capacity;
}
uint64_t glist_count(const struct glist *this) {
    return this->count;
}
bool glist_empty(const struct glist *this) {
    return this->count == 0;
}

void glist_clear(struct glist *this) {
    this->count = 0;
}
void glist_pop_back(struct glist *this) {
    if (this->count == 0) {
        return;
    }
    this->count--;
}


static bool glist_grow(struct glist *this) {
    const uint64_t new_capacity = this->capacity > 0 ? this->capacity * 2 : GLIST_DEFAULT_CAPACITY;
    void** new_ptr = malloc(sizeof(void*) * new_capacity);
    if (new_ptr == NULL) {
        return false;
    }
    if (this->data) {
        for (uint64_t i = 0; i < this->count; i++) {
            new_ptr[i] = this->data[i];
        }
        free(this->data);
    }
    this->data = new_ptr;
    this->capacity = new_capacity;
    return true;
}