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
DEFINE_TDICT(signatures, uint512_t, const char*, signatures_hash_fn, signatures_equals_fn, heap_module_allocate, heap_module_free);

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
    signatures_iterator it = signatures_begin(&integrity_module.signatures);
    signatures_node node;
    while (signatures_next(&integrity_module.signatures, &it, &node)) {
        FREE((void*)node.value);
    }
    signatures_destroy(&integrity_module.signatures);
}

struct integrity_result integrity_module_check(const void *content, const uint64_t content_size) {
    uint512_t hash;
    crypto_blake2b((uint8_t*)&hash, sizeof(hash), content, content_size);
    const char** name = signatures_get_ptr(&integrity_module.signatures, &hash);
    return (struct integrity_result){
        .trusted = name,
        .trusted_name = name ? *name : NULL,
    };
}

static int32_t integrity_module_hex_char_to_val(const char c) {
    if (c >= '0' && c <= '9') return (c - '0');
    if (c >= 'a' && c <= 'f') return (c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (c - 'A' + 10);
    return -1;
}
static bool integrity_module_try_parse_blake2b512(const char* string, uint512_t *output) {
    if (!string || !output) {
        return false;
    }

    uint8_t *bytes = (uint8_t *)output;

    for (uint64_t i = 0; i < 64; i++) {
        const int32_t hi = integrity_module_hex_char_to_val(string[i * 2]);
        if (hi < 0) return false;

        const int32_t lo = integrity_module_hex_char_to_val(string[i * 2 + 1]);
        if (lo < 0) return false;

        bytes[i] = (uint8_t)((hi << 4) | lo);
    }

    return string[128] == '\0';
}
static int integrity_module_handle_signature_entry(void* user, const char* section, const char* key, const char* value) {
    uint512_t hash;
    if (!integrity_module_try_parse_blake2b512(key, &hash)) {
        LOG(WARN, "Integrity module failed to parse hash: %s", key);
        return 1;
    }

    char* desc = strdup(value, heap_module_allocate);
    if (desc == NULL) {
        LOG(WARN, "Integrity module failed to allocate memory for description");
        return 1;
    }

    if (!signatures_try_add(&integrity_module.signatures, &hash, desc)) {
        LOG(WARN, "Integrity module failed to add signature entry");
        FREE(desc);
    }

    return 1;
}
static void integrity_module_parse_signatures() {
    file* f = disk_module_file_open((disk_path){.disk = 0, .path = "signatures.ini"}, file_mode_read);
    if (f == NULL) {
        LOG(WARN, "Integrity module failed to open signatures file");
        return;
    }

    const uint64_t f_size = disk_module_file_size(f);
    if (f_size == 0) {
        LOG(WARN, "Integrity module detected empty signatures file");
        disk_module_file_close(f);
        return;
    }

    char* buf = heap_module_allocate(f_size + 1);
    if (buf == NULL) {
        LOG(WARN, "Integrity module failed to allocate buffer for signatures file");
        disk_module_file_close(f);
        return;
    }

    const uint64_t read_bytes = disk_module_file_read(f, f_size, buf);
    disk_module_file_close(f);

    if (read_bytes != f_size) {
        LOG(WARN, "Integrity module failed to read signatures file");
        FREE(buf);
        return;
    }
    buf[f_size] = '\0';

    const int err = ini_parse_string(buf, integrity_module_handle_signature_entry, NULL);
    if (err != 0) {
        LOG(WARN, "Integrity module failed to parse signatures.ini at line %d", err);
    }

    FREE(buf);
    LOG(INFO, "Integrity module registered %llu signatures", signatures_count(&integrity_module.signatures));
}
