//
// Created by nikita on 16.12.2026.
//

#include "user_init_loader.h"


static const uint8_t script[] = {
#embed "../../../../cmake-build-release/applications/hello_world/hello_world.elf"
};
static const uint64_t script_size = sizeof(script);


struct user_init_script user_init_loader_load() {
    return (struct user_init_script){
        .data = script,
        .size = script_size
    };
}