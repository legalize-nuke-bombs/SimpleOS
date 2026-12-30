//
// Created by nikita on 20.12.2026.
//

#include "config_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tdict.h>
#include <shared/string.h>
#include <shared/hash.h>
#include "modules/core/logger_module/logger_module.h"
#include <shared/ini.h>


static uint64_t settings_hash_fn(const char *const *a) {
    return hash_string(*a);
}
static bool settings_equals_fn(const char *const *a, const char *const *b) {
    return strcmp(*a, *b) == 0;
}
TDICT_DEFINE(settings, const char*, char*, settings_hash_fn, settings_equals_fn, heap_module_allocate, heap_module_free);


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


setting_status config_module_get_bool(const char* key, const bool fallback, bool *output) {
    char **p = settings_get_ptr(&config_module.settings, &key);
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
    char **p = settings_get_ptr(&config_module.settings, &key);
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

    uint64_t number;
    if (!string_parse_u64(value, value + strlen(value), 10, &number)) {
        *output = fallback;
        return setting_status_type_error;
    }
    *output = number;
    return setting_status_ok;
}


setting_status config_module_get_string(const char* key, const char* fallback, const char **output) {
    char **p = settings_get_ptr(&config_module.settings, &key);
    if (p == NULL) {
        *output = fallback;
        return setting_status_not_found;
    }
    *output = *p;
    return setting_status_ok;
}


static void config_module_parse_config_file();

static void config_module_on_create() {
    settings_create(&config_module.settings);
    config_module_parse_config_file();
}
static void config_module_on_destroy() {
    settings_iterator iterator = settings_begin(&config_module.settings);
    const char *const *key;
    char **value;
    while (settings_next(&config_module.settings, &iterator, &key, &value)) {
        heap_module_free((void*)*key);
        heap_module_free(*value);
    }
    settings_destroy(&config_module.settings);
}


static int32_t config_module_handle_entry(void *user, const char *section, const char *key, const char *value) {
    if (section[0] != '\0') {
        LOG(WARN, "Config module ignored setting %s from unsupported section %s", key, section);
        return 1;
    }
    if (settings_get_ptr(&config_module.settings, &key) != NULL) {
        LOG(WARN, "Config module ignored duplicate setting %s", key);
        return 1;
    }

    const char *k = strdup(key, heap_module_allocate);
    char *v = strdup(value, heap_module_allocate);
    if (k == NULL || v == NULL) {
        LOG(WARN, "Config module failed to allocate memory for setting %s", key);
        heap_module_free((void*)k);
        heap_module_free(v);
        return 1;
    }
    if (!settings_try_add(&config_module.settings, &k, v)) {
        LOG(WARN, "Config module failed to add setting %s: out of memory", key);
        heap_module_free((void*)k);
        heap_module_free(v);
    }
    return 1;
}
static void config_module_parse_config_file() {
    const int64_t opened = disk_module_file_open("A:/config.ini", (file_mode){.access = file_access_read_only});
    if (opened < 0) {
        LOG(WARN, "Config module failed to open config file");
        return;
    }
    const file_handle f = (file_handle)opened;

    const int64_t file_size = disk_module_file_size(f);
    if (file_size <= 0) {
        LOG(WARN, file_size == 0 ? "Config module detected empty config file" : "Config module failed to get config file size");
        disk_module_file_close(f);
        return;
    }
    const uint64_t size = (uint64_t)file_size;

    const void *buf = disk_module_file_direct_read(f);
    if (buf == NULL) {
        LOG(WARN, "Config module failed to read config file");
        disk_module_file_close(f);
        return;
    }

    const int32_t err = ini_parse_buffer(buf, size, config_module_handle_entry, NULL);
    if (err) {
        LOG(WARN, "Config module failed to parse config.ini at line %d", err);
    }

    LOG(INFO, "Config module knows %llu settings", (unsigned long long)settings_count(&config_module.settings));

    disk_module_file_close(f);
}
