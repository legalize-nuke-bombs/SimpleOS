//
// Created by nikita on 19.12.2026.
//

#include "integrity_module.h"

#include "lib/string.h"
#include "modules/core/logger_module/logger_level.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/user/disk_module/disk_module.h"
#include "modules/user/heap_module/heap_module.h"
#include "lib/tdict.h"
#include "lib/monocypher/monocypher.h"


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
static void integrity_module_parse_signatures() {
    file* f = disk_module_file_open((disk_path){.disk = 0, .path = "signatures.txt"}, file_mode_read);
    if (f == NULL) {
        LOG(WARN, "Integrity module failed to find signatures file");
        return;
    }
    const uint64_t f_size = disk_module_file_size(f);
    if (f_size == 0) {
        LOG(WARN, "Integrity module detected empty signatures file");
        disk_module_file_close(f);
        return;
    }

    bool hash_expected = true;
    uint512_t hash;
    bool hash_ok = false;

    char line[1024];
    uint64_t line_len = 0;

    for (uint64_t i = 0; i < f_size; i++) {
        char c;
        disk_module_file_read(f, sizeof(c), &c);
        if (c != '\n' && c != '\r') {
            if (line_len >= (sizeof(line) / sizeof(char)) - 1) {
                LOG(WARN, "Integrity module detected too large line in signatures file");
            }
            else {
                line[line_len] = c;
                line_len++;
            }
        }
        if (c == '\n' || i == f_size - 1) {
            line[line_len] = '\0';
            line_len = 0;

            if (line[0] == '\0') {
                continue;
            }

            if (hash_expected) {
                if (integrity_module_try_parse_blake2b512(line, &hash)) {
                    hash_ok = true;
                }
                else {
                    LOG(WARN, "Integrity module failed to parse signatures file line %s (expected hash512)", line);
                    hash_ok = false;
                }
            }
            else {
                if (hash_ok) {
                    char* description = strdup(line, heap_module_allocate);
                    if (description == NULL) {
                        LOG(WARN, "Integrity module failed to allocate memory for description of signature entry");
                    }
                    else {
                        if (!signatures_try_add(&integrity_module.signatures, &hash, description)) {
                            LOG(WARN, "Integrity module failed to add signature entry");
                            FREE(description);
                        }
                    }
                }
            }
            hash_expected = !hash_expected;
        }
    }

    LOG(INFO, "Integrity module registered %llu signatures", signatures_count(&integrity_module.signatures));

    disk_module_file_close(f);
}
