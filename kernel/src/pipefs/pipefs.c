#include "pipefs.h"
#include "pipe_buffer.h"
#include "modules/user/heap_module/heap_module.h"


typedef struct pipe_record {
    pipe_buffer buffer;
    uint64_t record_size;
    uint64_t readers;
    uint64_t writers;
} pipe_record;

typedef struct pipe_file {
    file base;
    pipe_record *record;
} pipe_file;


static const file_vtable pipe_read_file_vtable;
static const file_vtable pipe_write_file_vtable;


static pipe_record* pipefs_get_record(file *source);
static bool pipe_file_on_create(file *base, void *context);
static void pipe_file_on_destroy(file *base);
static file* pipe_file_clone(file *base);
static int64_t pipe_file_read(file *base, uint64_t size, void *buffer);
static int64_t pipe_file_write(file *base, uint64_t size, const void *buffer);
static void pipe_record_destroy_if_unused(pipe_record *record);


file* pipefs_create(const uint64_t capacity, const uint64_t record_size, file_error *error) {
    if (error) {
        *error = file_error_invalid_argument;
    }
    if (capacity == 0 || capacity > INT64_MAX || record_size > capacity || (record_size && capacity % record_size)) {
        return nullptr;
    }

    pipe_record *record = heap_module_allocate0(sizeof(pipe_record));
    if (record == nullptr) {
        goto memory_error;
    }
    record->record_size = record_size;
    if (!pipe_buffer_create(&record->buffer, capacity)) {
        pipe_buffer_destroy(&record->buffer);
        heap_module_free(record);
        goto memory_error;
    }

    file *result = file_create(&pipe_write_file_vtable, file_access_write_only, record);
    if (result == nullptr) {
        pipe_buffer_destroy(&record->buffer);
        heap_module_free(record);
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
file* pipefs_open(file *source, const file_access access, file_error *error) {
    if (error) {
        *error = file_error_invalid_argument;
    }
    pipe_record *record = pipefs_get_record(source);
    if (record == nullptr) {
        if (error) {
            *error = file_error_bad_descriptor;
        }
        return nullptr;
    }
    if (access != file_access_read_only && access != file_access_write_only) {
        return nullptr;
    }
    if ((access == file_access_read_only ? record->readers : record->writers) == UINT64_MAX) {
        if (error) {
            *error = file_error_no_resources;
        }
        return nullptr;
    }

    const file_vtable *vtable = access == file_access_read_only ? &pipe_read_file_vtable : &pipe_write_file_vtable;
    file *result = file_create(vtable, access, record);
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


static pipe_record* pipefs_get_record(file *source) {
    if (source == nullptr || (source->vtable != &pipe_read_file_vtable && source->vtable != &pipe_write_file_vtable)) {
        return nullptr;
    }
    return ((pipe_file*)source)->record;
}
static bool pipe_file_on_create(file *base, void *context) {
    pipe_file *this = (pipe_file*)base;
    this->record = context;
    uint64_t *count = base->access == file_access_read_only ? &this->record->readers : &this->record->writers;
    if (*count == UINT64_MAX) {
        return false;
    }
    (*count)++;
    return true;
}
static void pipe_file_on_destroy(file *base) {
    pipe_file *this = (pipe_file*)base;
    if (base->access == file_access_read_only) {
        this->record->readers--;
    }
    else {
        this->record->writers--;
    }
    pipe_record_destroy_if_unused(this->record);
}
static file* pipe_file_clone(file *base) {
    pipe_file *this = (pipe_file*)base;
    return file_create(base->vtable, base->access, this->record);
}

static int64_t pipe_file_read(file *base, const uint64_t size, void *buffer) {
    pipe_file *this = (pipe_file*)base;
    pipe_record *record = this->record;
    if (record->record_size && size != record->record_size) {
        return file_error_invalid_argument;
    }
    if (pipe_buffer_empty(&record->buffer)) {
        return record->writers == 0 ? 0 : file_error_would_block;
    }
    if (record->record_size && pipe_buffer_count(&record->buffer) < record->record_size) {
        return file_error_io;
    }

    const uint64_t read = pipe_buffer_read(&record->buffer, size, buffer);
    return read > INT64_MAX ? file_error_io : (int64_t)read;
}
static int64_t pipe_file_write(file *base, const uint64_t size, const void *buffer) {
    pipe_file *this = (pipe_file*)base;
    pipe_record *record = this->record;
    if (record->readers == 0) {
        return file_error_broken_pipe;
    }
    if (record->record_size && size != record->record_size) {
        return file_error_invalid_argument;
    }
    if (pipe_buffer_full(&record->buffer) || (record->record_size && pipe_buffer_count(&record->buffer) + record->record_size > record->buffer.capacity)) {
        return file_error_would_block;
    }

    const uint64_t written = pipe_buffer_write(&record->buffer, size, buffer);
    if (record->record_size && written != size) {
        return file_error_io;
    }
    return written > INT64_MAX ? file_error_io : (int64_t)written;
}
static void pipe_record_destroy_if_unused(pipe_record *record) {
    if (record->readers || record->writers) {
        return;
    }
    pipe_buffer_destroy(&record->buffer);
    heap_module_free(record);
}


static const file_vtable pipe_read_file_vtable = {
    .size = sizeof(pipe_file),
    .on_create = pipe_file_on_create,
    .on_destroy = pipe_file_on_destroy,
    .clone = pipe_file_clone,
    .read = pipe_file_read,
};
static const file_vtable pipe_write_file_vtable = {
    .size = sizeof(pipe_file),
    .on_create = pipe_file_on_create,
    .on_destroy = pipe_file_on_destroy,
    .clone = pipe_file_clone,
    .write = pipe_file_write,
};
