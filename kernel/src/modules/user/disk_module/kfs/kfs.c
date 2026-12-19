//
// Created by nikita on 18.12.2026.
//

#include "kfs.h"
#include "modules/user/heap_module/heap_module.h"
#include "lib/string.h"
#include "lib/memory.h"
#include "modules/core/logger_module/logger_module.h"


static const uint8_t signatures[] = {
#embed <signatures.txt>
};
static const uint8_t hello_world[] = {
#embed <hello_world.elf>
};
static const uint8_t entropy[] = {
#embed <entropy.elf>
};
typedef struct {
    const char *name;
    const uint8_t *data;
    uint64_t size;
} kfs_embed_record;
#define EMBED_FILE(var_name, file_name) { .name = file_name, .data = var_name, .size = sizeof(var_name) }
static const kfs_embed_record kfs_embeds[] = {
    EMBED_FILE(signatures, "signatures.txt"),
    EMBED_FILE(hello_world, "hello_world.elf"),
    EMBED_FILE(entropy, "entropy.elf"),
};
static const uint64_t kfs_embeds_len = sizeof(kfs_embeds) / sizeof(kfs_embed_record);
static void kfs_validate_embeds() {
    for (uint64_t i = 0; i < kfs_embeds_len; i++) {
        const kfs_embed_record *record = &kfs_embeds[i];
        if (record->data == NULL || record->size == 0) {
            LOG(WARN, "KFS detected empty embed file %s", record->name);
        }
    }
}
static const kfs_embed_record* kfs_try_find_embed(const char *name) {
    if (name == NULL) {
        return NULL;
    }
    for (uint64_t i = 0; i < kfs_embeds_len; i++) {
        if (strcmp(kfs_embeds[i].name, name) == 0) {
            return &kfs_embeds[i];
        }
    }
    return NULL;
}



typedef struct {
    file base;
    file_mode mode;
    const kfs_embed_record* record;
    uint64_t iterator;
} kfs_file;


typedef struct {
    filesystem base;
} kfs;



static bool kfs_on_create(filesystem *base, filesystem_init_context *context) {
    kfs_validate_embeds();
    return true;
}
static void kfs_on_destroy(filesystem *base) {

}

static file* kfs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode != file_mode_read) {
        return NULL;
    }
    const kfs_embed_record *record = kfs_try_find_embed(path);
    if (record == NULL) {
        return NULL;
    }
    kfs_file *f = CALLOC(sizeof(kfs_file));
    if (f == NULL) {
        return NULL;
    }
    f->base.fs = base;
    f->mode = mode;
    f->record = record;
    return (file*)f;
}
static bool kfs_file_close(filesystem *base, file *bf) {
    FREE(bf);
    return true;
}

static uint64_t kfs_file_size(filesystem *base, file *bf) {
    kfs_file *f = (kfs_file*)bf;
    return f->record->size;
}

static uint64_t kfs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    kfs_file *f = (kfs_file*)bf;
    if (f->iterator >= f->record->size) {
        return 0;
    }
    const uint64_t remaining = f->record->size - f->iterator;
    const uint64_t to_read = size < remaining ? size : remaining;
    memcpy(buffer, f->record->data + f->iterator, to_read);
    f->iterator += to_read;
    return to_read;
}



const filesystem_vtable kfs_vtable = {
    .name = "kfs",
    .size = sizeof(kfs),
    .on_create = kfs_on_create,
    .on_destroy = kfs_on_destroy,
    .file_open = kfs_file_open,
    .file_close = kfs_file_close,
    .file_size = kfs_file_size,
    .file_read = kfs_file_read
};
