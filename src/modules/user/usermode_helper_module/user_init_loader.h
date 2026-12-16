//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_USER_INIT_LOADER_H
#define SIMPLEOS_USER_INIT_LOADER_H

#include "../../../lib/types.h"

struct user_init_script {
    const uint8_t* data;
    const uint64_t size;
};

struct user_init_script user_init_loader_load();

#endif //SIMPLEOS_USER_INIT_LOADER_H
