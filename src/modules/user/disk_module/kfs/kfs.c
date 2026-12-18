//
// Created by nikita on 18.12.2026.
//


#include "kfs.h"
#include "../../heap_module/heap_module.h"
#include "lib/math.h"
#include "lib/string.h"
#include "lib/memory.h"


typedef struct {
    const char *name;
    uint8_t *data;
    uint64_t size;
} kfs_file_record;


typedef struct {
    kfs_file_record *record;
    uint64_t iterator;
} kfs_file;


typedef struct {
    filesystem base;

    kfs_file_record *files;
    uint64_t files_count;
} kfs;



static kfs_file_record* kfs_try_find_record(filesystem *base, const char *name) {
    kfs *this = (kfs*)base;
    for (uint64_t i = 0; i < this->files_count; i++) {
        kfs_file_record *record = &this->files[i];
        if (strcmp(record->name, name) == 0) {
            return record;
        }
    }
    return NULL;
}



static file* kfs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode != file_mode_read) {
        return NULL;
    }
    kfs_file_record *record = kfs_try_find_record(base, path);
    if (record == NULL) {
        return NULL;
    }
    kfs_file *f = CALLOC(sizeof(kfs_file));
    if (f == NULL) {
        return NULL;
    }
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
    const uint64_t available = f->record->size - f->iterator;
    const uint64_t to_read = minu64(size, available);
    memcpy(buffer, f->record->data + f->iterator, to_read);
    f->iterator += to_read;
    return to_read;
}



extern const filesystem_vtable kfs_vtable = {
    .name = "kfs",
    .size = sizeof(kfs),
    .file_open = kfs_file_open,
    .file_close = kfs_file_close,
    .file_size = kfs_file_size,
    .file_read = kfs_file_read
};