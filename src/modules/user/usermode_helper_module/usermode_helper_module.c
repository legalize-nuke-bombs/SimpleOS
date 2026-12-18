//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "../../../lib/string.h"
#include "user_init_loader.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/api_module/api_module.h"
#include "modules/user/elf_module/elf_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"


#define USERMODE_HELPER_TASKS_NUM 2


static void usermode_helper_module_on_create();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&elf_module, &scheduler_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;


static void usermode_helper_module_on_create() {
    const struct user_init_script script = user_init_loader_load();

    uint8_t hash[64];
    crypto_blake2b(hash, sizeof(hash), script.data, script.size);

    char buffer[256];
    for (uint64_t i = 0; i < sizeof(hash); i++) {
        snprintf(buffer + i * 2, 3, "%02x", hash[i]);
    }
    buffer[sizeof(hash) * 2] = '\0';

    LOG(INFO, "Usermode helper module found script size %llu blake2b%llu %s", script.size, sizeof(hash) * 8, buffer);

    const api *api = api_module_get_api();
    for (uint64_t i = 0; i < USERMODE_HELPER_TASKS_NUM; i++) {
        struct elf_loaded_image image;
        const enum elf_status status = elf_module_load(script.data, script.size, &image);
        if (status != elf_status_ok) {
            LOG(WARN, "Usermode helper module unable to load init task %llu: %llu", i, status);
            continue;
        }

        if (!scheduler_module_register_task(image.entry, image.memory, image.pages_num, api)) {
            LOG(WARN, "Usermode helper module unable to register init task %llu", i);
            if (!elf_module_unload(&image)) {
                LOG(WARN, "Usermode helper module unable to release init task image %llu", i);
            }
        }
    }
}
