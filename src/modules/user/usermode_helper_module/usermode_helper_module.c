//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "../../../lib/string.h"
#include "user_init_loader.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../../core/logger_module/logger_module.h"
#include "modules/user/elf_module/elf_module.h"


static void usermode_helper_module_on_start();
static void usermode_helper_module_on_stop();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_start = usermode_helper_module_on_start,
    .base.on_stop = usermode_helper_module_on_stop,
    MODULE_DEPS(&elf_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;


static void usermode_helper_module_on_start() {
    const struct user_init_script script = user_init_loader_load();

    uint8_t hash[64];
    crypto_blake2b(hash, sizeof(hash), script.data, script.size);

    char buffer[256];
    for (uint64_t i = 0; i < sizeof(hash); i++) {
        snprintf(buffer + i * 2, 3, "%02x", hash[i]);
    }
    buffer[sizeof(hash) * 2] = '\0';

    LOG(INFO, "Usermode helper module found script size %llu blake2b%llu %s", script.size, sizeof(hash) * 8, buffer);

    LOG(INFO, "Elf execution result: %llu", elf_module_execute(script.data, script.size));
}
static void usermode_helper_module_on_stop() {

}