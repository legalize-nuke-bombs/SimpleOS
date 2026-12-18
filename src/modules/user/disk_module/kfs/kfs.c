//
// Created by nikita on 18.12.2026.
//

#include "kfs.h"
#include "../../heap_module/heap_module.h"
#include "lib/math.h"
#include "lib/string.h"
#include "lib/memory.h"


#define KFS_FILES_LIST_DEFAULT_CAPACITY 8
#define KFS_FILE_DEFAULT_CAPACITY 128


typedef struct {
    char *name;
    uint8_t *data;
    uint64_t capacity;
    uint64_t size;
} kfs_file_record;


typedef struct {
    file_mode mode;
    uint64_t record_id;
    uint64_t iterator;
} kfs_file;


typedef struct {
    filesystem base;

    kfs_file_record *files;
    uint64_t files_capacity;
    uint64_t files_count;
} kfs;


static kfs_file_record* kfs_get_record(const filesystem *base, const uint64_t index) {
    const kfs *this = (const kfs*)base;
    return &this->files[index];
}

static bool kfs_try_find_record(const filesystem *base, const char *name, uint64_t *id) {
    const kfs *this = (const kfs*)base;
    for (uint64_t i = 0; i < this->files_count; i++) {
        const kfs_file_record *record = &this->files[i];
        if (strcmp(record->name, name) == 0) {
            *id = i;
            return true;
        }
    }
    return false;
}

static char* kfs_strdup(const char *src) {
    const uint64_t len = strlen(src);
    char *dst = CALLOC(len + 1);
    if (dst != NULL) {
        memcpy(dst, src, len + 1);
    }
    return dst;
}


static bool kfs_try_create_record(filesystem *base, const char *name, uint64_t *id) {
    kfs *this = (kfs*)base;
    char *name_copy = kfs_strdup(name);
    if (name_copy == NULL) {
        return false;
    }

    if (this->files_count >= this->files_capacity) {
        const uint64_t new_files_capacity = this->files_capacity ? 2 * this->files_capacity : KFS_FILES_LIST_DEFAULT_CAPACITY;
        kfs_file_record *new_files = CALLOC(new_files_capacity * sizeof(kfs_file_record));
        if (new_files == NULL) {
            FREE(name_copy);
            return false;
        }
        if (this->files) {
            memcpy(new_files, this->files, this->files_count * sizeof(kfs_file_record));
            FREE(this->files);
        }
        this->files = new_files;
        this->files_capacity = new_files_capacity;
    }

    this->files[this->files_count] = (kfs_file_record){
        .name = name_copy
    };
    *id = this->files_count;
    this->files_count++;
    return true;
}


static void kfs_on_destroy(filesystem *base) {
    const kfs *this = (kfs*)base;
    for (uint64_t i = 0; i < this->files_count; i++) {
        FREE(this->files[i].name);
        FREE(this->files[i].data);
    }
    FREE(this->files);
}

static file* kfs_file_open(filesystem *base, const char *path, const file_mode mode) {
    uint64_t record_id;
    const bool exists = kfs_try_find_record(base, path, &record_id);
    if ((file_mode_requires_file_existence(mode) && !exists) || (file_mode_requires_file_absence(mode) && exists)) {
        return NULL;
    }

    kfs_file *f = CALLOC(sizeof(kfs_file));
    if (f == NULL) {
        return NULL;
    }

    if (!exists) {
        if (!kfs_try_create_record(base, path, &record_id)) {
            FREE(f);
            return NULL;
        }
    }

    f->mode = mode;
    f->record_id = record_id;
    return (file*)f;
}

static bool kfs_file_close(filesystem *base, file *bf) {
    FREE(bf);
    return true;
}

static uint64_t kfs_file_size(filesystem *base, file *bf) {
    const kfs_file *f = (const kfs_file*)bf;
    return kfs_get_record(base, f->record_id)->size;
}

static uint64_t kfs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    kfs_file *f = (kfs_file*)bf;
    const kfs_file_record *record = kfs_get_record(base, f->record_id);
    if (!file_mode_can_read(f->mode) || f->iterator >= record->size) {
        return 0;
    }
    const uint64_t available = record->size - f->iterator;
    const uint64_t to_read = minu64(size, available);
    memcpy(buffer, record->data + f->iterator, to_read);
    f->iterator += to_read;
    return to_read;
}

static uint64_t kfs_file_write(filesystem *base, file *bf, const void *buffer, const uint64_t size) {
    kfs_file *f = (kfs_file*)bf;
    kfs_file_record *record = kfs_get_record(base, f->record_id);
    if (!file_mode_can_write(f->mode)) {
        return 0;
    }
    if (f->iterator + size > record->capacity) {
        uint64_t new_capacity = record->capacity ? record->capacity : KFS_FILE_DEFAULT_CAPACITY;
        while (f->iterator + size > new_capacity) {
            new_capacity *= 2;
        }
        uint8_t *new_data = CALLOC(new_capacity);
        if (new_data == NULL) {
            return 0;
        }
        if (record->data) {
            memcpy(new_data, record->data, record->size);
            FREE(record->data);
        }
        record->data = new_data;
        record->capacity = new_capacity;
    }
    memcpy(record->data + f->iterator, buffer, size);
    f->iterator += size;
    record->size = maxu64(f->iterator, record->size);
    return size;
}


const filesystem_vtable kfs_vtable = {
    .name = "kfs",
    .size = sizeof(kfs),
    .on_destroy = kfs_on_destroy,
    .file_open = kfs_file_open,
    .file_close = kfs_file_close,
    .file_size = kfs_file_size,
    .file_read = kfs_file_read,
    .file_write = kfs_file_write
};
