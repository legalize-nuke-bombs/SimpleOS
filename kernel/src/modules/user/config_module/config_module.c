//
// Created by nikita on 20.12.2026.
//

#include "config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tdict.h>
#include <shared/string.h>
#include "modules/core/logger_module/logger_module.h"
#include <shared/ini.h>


static uint64_t settings_hash_fn(const char **a) {
    const uint8_t *p = (const uint8_t *)(*a);
    uint64_t hash = 14695981039346656037ULL;
    while (*p != '\0') {
        hash ^= (uint64_t)(*p++);
        hash *= 1099511628211ULL;
    }
    return hash;
}
static bool settings_equals_fn(const char **a, const char **b) {
    return strcmp(*a, *b) == 0;
}
DEFINE_TDICT(settings, char*, const char*, settings_hash_fn, settings_equals_fn, heap_module_allocate, heap_module_free);


static void config_module_on_create();
static void config_module_on_destroy();

const struct user_module_vtable config_module_vtable = {
    .base.name = "config",
    .base.on_create = config_module_on_create,
    .base.on_destroy = config_module_on_destroy,
    MODULE_DEPS(&disk_module, &heap_module)
};
struct config_module {
    struct user_module user_module;
    settings settings;
} config_module;



static void config_module_parse_config_file();

static void config_module_on_create() {
    settings_create(&config_module.settings);
    config_module_parse_config_file();
}
static void config_module_on_destroy() {
    settings_iterator it = settings_begin(&config_module.settings);
    settings_node node;
    while (settings_next(&config_module.settings, &it, &node)) {
        FREE(*node.key);
        FREE((void *)*node.value);
    }
    settings_destroy(&config_module.settings);
}


static int config_module_handle_entry(void *user, const char *section, const char *key, const char *value) {
    char *k = strdup(key, heap_module_allocate);
    char *v = strdup(value, heap_module_allocate);
    if (!k || !v || !settings_try_add(&config_module.settings, &k, v)) {
        FREE(k);
        FREE(v);
    }
    return 1;
}
static void config_module_parse_config_file() {
    file_handle f = disk_module_file_open("A:/config.ini", (file_mode){.access = file_access_read_only});
    if (f == FILE_HANDLE_INVALID) {
        LOG(WARN, "Config module failed to open config file");
        return;
    }

    const uint64_t size = disk_module_file_size(f);
    if (size == 0) {
        LOG(WARN, "Config module detected empty config file");
        disk_module_file_close(f);
        return;
    }

    const void *buf = disk_module_file_direct_read(f);
    if (buf == NULL) {
        LOG(WARN, "Config module failed to read config file");
        disk_module_file_close(f);
        return;
    }

    const int32_t err = ini_parse_buffer(buf, size, config_module_handle_entry, NULL);
    if (err != 0) {
        LOG(WARN, "Config module failed to parse config.ini at line %d", err);
    }

    LOG(INFO, "Config module knows %llu settings", settings_count(&config_module.settings));

    disk_module_file_close(f);
}




setting_status config_module_get_bool(const char* key, const bool fallback, bool *output) {
    const char** p = settings_get_ptr(&config_module.settings, &key);
    if (p == NULL) {
        *output = fallback;
        return setting_status_not_found;
    }
    const char* value = *p;
    if (strcmp(value, "0") == 0 || strcmp_case_soft(value, "false") == 0 || strcmp_case_soft(value, "no") == 0) {
        *output = false;
        return setting_status_ok;
    }
    if (strcmp(value, "1") == 0 || strcmp_case_soft(value, "true") == 0 || strcmp_case_soft(value, "yes") == 0) {
        *output = true;
        return setting_status_ok;
    }
    *output = fallback;
    return setting_status_type_error;
}


setting_status config_module_get_u64(const char* key, const uint64_t fallback, uint64_t *output) {
    const char** p = settings_get_ptr(&config_module.settings, &key);
    if (p == NULL) {
        *output = fallback;
        return setting_status_not_found;
    }

    const char *value = *p;
    while (is_space(*value)) value++;
    if (*value == '-') {
        *output = fallback;
        return setting_status_type_error;
    }

    char *end = NULL;
    const uint64_t number = strtoull(value, &end, 10);
    if (end == value || *end != '\0') {
        *output = fallback;
        return setting_status_type_error;
    }
    *output = number;
    return setting_status_ok;
}


setting_status config_module_get_string(const char* key, const char* fallback, const char **output) {
    const char** p = settings_get_ptr(&config_module.settings, &key);
    if (p == NULL) {
        *output = fallback;
        return setting_status_not_found;
    }
    *output = *p;
    return setting_status_ok;
}