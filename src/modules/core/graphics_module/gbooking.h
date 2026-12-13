//
// Created by nikita on 13.12.2026.
//

#ifndef SIMPLEOS_GBOOKING_H
#define SIMPLEOS_GBOOKING_H

#include "gpriority.h"

struct gbooking {
    const void *client;
    enum gpriority priority;
    void (*on_available)();
    void (*on_revoke)();
};

#endif //SIMPLEOS_GBOOKING_H
