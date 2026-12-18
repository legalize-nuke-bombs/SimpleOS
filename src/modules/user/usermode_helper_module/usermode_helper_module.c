//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include "../../../lib/string.h"
#include "user_init_loader.h"
#include "../../../lib/monocypher/monocypher.h"
#include "../../core/logger_module/logger_module.h"
#include "../../core/api_module/api_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "../../../lib/elf/elf.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"


#define USERMODE_HELPER_TASKS_NUM 2


static void usermode_helper_module_on_create();
static void *usermode_helper_module_allocate(uint64_t size);
static bool usermode_helper_module_free(void *memory, uint64_t size);
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&memory_module, &scheduler_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;


static void *usermode_helper_module_allocate(const uint64_t size) {
    if (size == 0 || size % MPAGE_SIZE != 0) {
        return NULL;
    }
    return memory_module_reserve_pages(size / MPAGE_SIZE);
}
static bool usermode_helper_module_free(void *memory, const uint64_t size) {
    if (memory == NULL || size == 0 || size % MPAGE_SIZE != 0) {
        return false;
    }
    return memory_module_free_pages(memory, size / MPAGE_SIZE);
}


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
    const struct elf_allocator allocator = {
        .allocate = usermode_helper_module_allocate,
        .free = usermode_helper_module_free,
    };
    for (uint64_t i = 0; i < USERMODE_HELPER_TASKS_NUM; i++) {
        struct elf_image image;
        const enum elf_status status = elf_image_create(&image, script.data, script.size, MPAGE_SIZE, allocator);
        if (status != elf_status_ok) {
            LOG(WARN, "Usermode helper module unable to load init task %llu: %llu", i, status);
            continue;
        }

        if (!scheduler_module_register_task(&image, api)) {
            LOG(WARN, "Usermode helper module unable to register init task %llu", i);
            if (!elf_image_destroy(&image)) {
                LOG(WARN, "Usermode helper module unable to release init task image %llu", i);
            }
        }
    }
}
