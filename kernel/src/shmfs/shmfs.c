#include "shmfs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/memory.h>


typedef struct shm_record {
    uint8_t *data;
    uint64_t size;
    uint64_t references;
} shm_record;

typedef struct shm_file {
    file base;
    shm_record *record;
    uint64_t cursor;
} shm_file;


static const file_vtable shm_file_vtable;


static bool shm_file_on_create(file *base, void *context);
static void shm_file_on_destroy(file *base);
static file* shm_file_clone(file *base);
static uint64_t shm_file_size(file *base);
static int64_t shm_file_read(file *base, uint64_t size, void *buffer);
static int64_t shm_file_write(file *base, uint64_t size, const void *buffer);
static int64_t shm_file_seek(file *base, int64_t offset, file_seek_origin origin);
static const void* shm_file_direct_read(file *base);
static void* shm_file_direct_write(file *base);
static void shm_record_destroy(shm_record *record);


file* shmfs_create(const uint64_t size, file_error *error) {
    if (error) {
        *error = file_error_invalid_argument;
    }
    if (size == 0 || size > INT64_MAX) {
        return nullptr;
    }

    shm_record *record = heap_module_allocate0(sizeof(shm_record));
    if (record == nullptr) {
        goto memory_error;
    }
    record->data = heap_module_allocate0(size);
    if (record->data == nullptr) {
        heap_module_free(record);
        goto memory_error;
    }
    record->size = size;

    file *result = file_create(&shm_file_vtable, file_access_write_only, record);
    if (result == nullptr) {
        shm_record_destroy(record);
        goto memory_error;
    }
    if (error) {
        *error = file_error_ok;
    }
    return result;

memory_error:
    if (error) {
        *error = file_error_memory;
    }
    return nullptr;
}
file* shmfs_open(file *source, const file_access access, file_error *error) {
    if (error) {
        *error = file_error_invalid_argument;
    }
    if (source == nullptr || source->vtable != &shm_file_vtable) {
        if (error) {
            *error = file_error_bad_descriptor;
        }
        return nullptr;
    }
    if (access != file_access_read_only && access != file_access_write_only) {
        return nullptr;
    }

    shm_record *record = ((shm_file*)source)->record;
    if (record->references == UINT64_MAX) {
        if (error) {
            *error = file_error_no_resources;
        }
        return nullptr;
    }
    file *result = file_create(&shm_file_vtable, access, record);
    if (result == nullptr) {
        if (error) {
            *error = file_error_memory;
        }
        return nullptr;
    }
    if (error) {
        *error = file_error_ok;
    }
    return result;
}


static bool shm_file_on_create(file *base, void *context) {
    shm_file *this = (shm_file*)base;
    this->record = context;
    if (this->record->references == UINT64_MAX) {
        return false;
    }
    this->record->references++;
    return true;
}
static void shm_file_on_destroy(file *base) {
    shm_file *this = (shm_file*)base;
    this->record->references--;
    if (this->record->references == 0) {
        shm_record_destroy(this->record);
    }
}
static file* shm_file_clone(file *base) {
    shm_file *this = (shm_file*)base;
    return file_create(base->vtable, base->access, this->record);
}
static uint64_t shm_file_size(file *base) {
    shm_file *this = (shm_file*)base;
    return this->record->size;
}
static int64_t shm_file_read(file *base, const uint64_t size, void *buffer) {
    shm_file *this = (shm_file*)base;
    if (this->cursor >= this->record->size) {
        return 0;
    }
    const uint64_t remaining = this->record->size - this->cursor;
    const uint64_t read = size < remaining ? size : remaining;
    memcpy(buffer, this->record->data + this->cursor, read);
    this->cursor += read;
    return (int64_t)read;
}
static int64_t shm_file_write(file *base, const uint64_t size, const void *buffer) {
    shm_file *this = (shm_file*)base;
    if (this->cursor >= this->record->size) {
        return file_error_would_block;
    }
    const uint64_t remaining = this->record->size - this->cursor;
    const uint64_t written = size < remaining ? size : remaining;
    memcpy(this->record->data + this->cursor, buffer, written);
    this->cursor += written;
    return (int64_t)written;
}
static int64_t shm_file_seek(file *base, const int64_t offset, const file_seek_origin origin) {
    shm_file *this = (shm_file*)base;
    return file_seek_apply(&this->cursor, this->record->size, offset, origin);
}
static const void* shm_file_direct_read(file *base) {
    shm_file *this = (shm_file*)base;
    return this->record->data;
}
static void* shm_file_direct_write(file *base) {
    shm_file *this = (shm_file*)base;
    return this->record->data;
}
static void shm_record_destroy(shm_record *record) {
    heap_module_free(record->data);
    heap_module_free(record);
}


static const file_vtable shm_file_vtable = {
    .size = sizeof(shm_file),
    .on_create = shm_file_on_create,
    .on_destroy = shm_file_on_destroy,
    .clone = shm_file_clone,
    .get_size = shm_file_size,
    .read = shm_file_read,
    .write = shm_file_write,
    .seek = shm_file_seek,
    .direct_read = shm_file_direct_read,
    .direct_write = shm_file_direct_write,
};
