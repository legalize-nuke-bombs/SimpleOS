//
// Created by nikita on 19.12.2026.
//

#include "integrity_module.h"
#include <shared/string.h>
#include "modules/core/logger_module/logger_level.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tdict.h>
#include <shared/monocypher/monocypher.h>
#include <shared/ini.h>

static uint64_t signatures_hash_fn(const uint512_t *a) {
    return a->data[0];
}
static bool signatures_equals_fn(const uint512_t *a, const uint512_t *b) {
    return memcmp(a, b, sizeof(uint512_t)) == 0;
}
TDICT_DEFINE(signatures, uint512_t, char*, signatures_hash_fn, signatures_equals_fn, heap_module_allocate, heap_module_free);

static void integrity_module_on_create();
static void integrity_module_on_destroy();
const struct user_module_vtable integrity_module_vtable = {
    .base.name = "integrity",
    .base.on_create = integrity_module_on_create,
    .base.on_destroy = integrity_module_on_destroy,
    MODULE_DEPS(&disk_module, &heap_module)
};
struct integrity_module {
    struct user_module base;
    signatures signatures;
} integrity_module;

static void integrity_module_parse_signatures();
static void integrity_module_on_create() {
    signatures_create(&integrity_module.signatures);
    integrity_module_parse_signatures();
}
static void integrity_module_on_destroy() {
    signatures_iterator iterator = signatures_begin(&integrity_module.signatures);
    char **value;
    while (signatures_next(&integrity_module.signatures, &iterator, nullptr, &value)) {
        heap_module_free(*value);
    }
    signatures_destroy(&integrity_module.signatures);
}

const char *integrity_module_check(const void *content, const uint64_t content_size) {
    if (content == nullptr && content_size > 0) {
        return nullptr;
    }
    uint512_t hash;
    crypto_blake2b((uint8_t*)&hash, sizeof(hash), content, content_size);
    char **name = signatures_get_ptr(&integrity_module.signatures, &hash);
    return name != nullptr ? *name : nullptr;
}

static int32_t integrity_module_hex_char_to_val(const char c) {
    if (c >= '0' && c <= '9') return (c - '0');
    if (c >= 'a' && c <= 'f') return (c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (c - 'A' + 10);
    return -1;
}
static bool integrity_module_try_parse_blake2b512(const char* string, uint512_t *output) {
    if (string == nullptr || output == nullptr) {
        return false;
    }

    uint8_t *bytes = (uint8_t *)output;

    for (uint64_t i = 0; i < sizeof(*output); i++) {
        const int32_t hi = integrity_module_hex_char_to_val(string[i * 2]);
        if (hi < 0) return false;

        const int32_t lo = integrity_module_hex_char_to_val(string[i * 2 + 1]);
        if (lo < 0) return false;

        bytes[i] = (uint8_t)((hi << 4) | lo);
    }

    return string[sizeof(*output) * 2] == '\0';
}
typedef struct integrity_parse_stats {
    uint64_t unsupported;
    uint64_t invalid;
    uint64_t duplicates;
    uint64_t memory_failures;
} integrity_parse_stats;


static int32_t integrity_module_handle_signature_entry(void* user, const char* section, const char* key, const char* value) {
    integrity_parse_stats *const stats = user;
    if (section[0] != '\0') {
        stats->unsupported++;
        return 1;
    }

    uint512_t hash;
    if (!integrity_module_try_parse_blake2b512(key, &hash)) {
        stats->invalid++;
        return 1;
    }
    if (signatures_get_ptr(&integrity_module.signatures, &hash) != nullptr) {
        stats->duplicates++;
        return 1;
    }

    char* desc = strdup(value, heap_module_allocate);
    if (desc == nullptr) {
        stats->memory_failures++;
        return 1;
    }

    if (!signatures_try_add(&integrity_module.signatures, &hash, desc)) {
        stats->memory_failures++;
        heap_module_free(desc);
    }

    return 1;
}
static void integrity_module_parse_signatures() {
    file *f = disk_module_file_open("A:/signatures.ini", (file_mode){.access = file_access_read_only}, nullptr);
    if (f == nullptr) {
        LOG(WARN, "Integrity module failed to open signatures file");
        return;
    }

    const int64_t opened_size = file_size(f);
    if (opened_size <= 0) {
        LOG(WARN, opened_size == 0 ? "Integrity module detected empty signatures file" : "Integrity module failed to get signatures file size");
        file_close(f);
        return;
    }
    const uint64_t f_size = (uint64_t)opened_size;

    const void* buf = file_direct_read(f);
    if (buf == nullptr) {
        LOG(WARN, "Integrity module failed to read signatures file");
        file_close(f);
        return;
    }

    integrity_parse_stats stats = {0};
    const int32_t err = ini_parse_buffer(buf, f_size, integrity_module_handle_signature_entry, &stats);
    if (err) {
        LOG(WARN, "Integrity module failed to parse signatures.ini at line %d", err);
    }
    if (stats.unsupported || stats.invalid || stats.duplicates || stats.memory_failures) {
        LOG(WARN, "Integrity module rejected entries: unsupported=%llu invalid=%llu duplicates=%llu memory=%llu", (unsigned long long)stats.unsupported, (unsigned long long)stats.invalid, (unsigned long long)stats.duplicates, (unsigned long long)stats.memory_failures);
    }

    LOG(INFO, "Integrity module registered %llu signatures", (unsigned long long)signatures_count(&integrity_module.signatures));
    file_close(f);
}
