//
// Created by nikita on 16.12.2026.
//

#include "usermode_helper_module.h"
#include <shared/string.h>
#include "modules/core/logger_module/logger_module.h"
#include "modules/user/config_module/config_module.h"
#include "modules/user/scheduler_module/scheduler_module.h"
#include "modules/user/scheduler_api_module/scheduler_api_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/heap_module/heap_module.h"


#define USERMODE_HELPER_ARGS_MAX 16
#define USERMODE_HELPER_MAX_WORDS (USERMODE_HELPER_ARGS_MAX + 1)


static void usermode_helper_module_on_create();
const struct user_module_vtable usermode_helper_module_vtable = {
    .base.name = "usermode_helper",
    .base.on_create = usermode_helper_module_on_create,
    MODULE_DEPS(&disk_module, &scheduler_module, &scheduler_api_module, &config_module, &heap_module)
};
struct usermode_helper_module {
    struct user_module base;
} usermode_helper_module;



static void usermode_helper_module_on_create() {
    const char* init;
    if (config_module_get_string("init", "A:/initd.elf", &init) != setting_status_ok) {
        LOG(WARN, "Usermode helper module failed to find init setting, fallback to %s", init);
    }
    LOG(INFO, "Usermode helper init=%s", init);

    char *copy = strdup(init, heap_module_allocate);
    if (copy == NULL) {
        LOG(WARN, "Usermode helper module failed to copy init command");
        return;
    }

    const char *cursor = copy;
    const char *words[USERMODE_HELPER_MAX_WORDS];
    uint64_t words_num = 0;
    while (words_num < USERMODE_HELPER_MAX_WORDS) {
        uint64_t word_size;
        const char *word = string_next_word(&cursor, " \t\r\n", &word_size);
        if (word == NULL) {
            break;
        }
        ((char*)word)[word_size] = '\0';
        words[words_num++] = word;
    }
    if (words_num == 0) {
        LOG(WARN, "Usermode helper module init command is empty");
        heap_module_free(copy);
        return;
    }
    if (words_num == USERMODE_HELPER_MAX_WORDS && string_next_word(&cursor, " \t\r\n", NULL) != NULL) {
        LOG(WARN, "Usermode helper module init command has too many arguments");
        heap_module_free(copy);
        return;
    }

    const char *path = words[0];
    const int64_t opened = disk_module_file_open(path, (file_mode){.access = file_access_read_only});
    if (opened < 0) {
        LOG(WARN, "Usermode helper module failed to open %s", path);
        heap_module_free(copy);
        return;
    }
    const file_handle file = (file_handle)opened;

    const int64_t file_size = disk_module_file_size(file);
    if (file_size <= 0) {
        LOG(WARN, file_size == 0 ? "Usermode helper module %s is empty" : "Usermode helper module failed to get %s size", path);
        disk_module_file_close(file);
        heap_module_free(copy);
        return;
    }
    const uint64_t size = (uint64_t)file_size;

    const void *data = disk_module_file_direct_read(file);
    if (data == NULL) {
        LOG(WARN, "Usermode helper module failed to read %s", path);
        disk_module_file_close(file);
        heap_module_free(copy);
        return;
    }

    const task_execute_result result = scheduler_module_register_task(0, path, data, size, false, words_num - 1, words + 1);
    if (!result.ok) {
        LOG(WARN, "Usermode helper module failed to register init %s: error=%d", path, result.error);
    }

    disk_module_file_close(file);
    heap_module_free(copy);
}
