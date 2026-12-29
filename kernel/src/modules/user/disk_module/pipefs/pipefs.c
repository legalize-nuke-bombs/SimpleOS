#include "pipefs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tqueue/dtqueue.h>


#define PIPE_DEFAULT_MAX_SIZE (4 * 1024)
DTQUEUE_DEFINE(pipe_buffer, char, PIPE_DEFAULT_MAX_SIZE, heap_module_allocate, heap_module_free);


typedef struct {
    pipe_buffer buffer;
    bool rewrite_on_overflow;
    bool clear_on_overflow;
    uint64_t record_size;
} pipefs_file;

typedef struct {
    filesystem base;
} pipefs;


static file* pipefs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode.access != file_access_read_write || mode.existence == file_must_exist || !mode.handle.has_max_size) {
        return NULL;
    }

    pipefs_file *f = heap_module_allocate0(sizeof(pipefs_file));
    if (f == NULL) {
        return NULL;
    }
    const uint64_t max_size = mode.handle.max_size;
    const uint64_t record_size = mode.handle.has_record_size ? mode.handle.record_size : 0;
    if ((record_size != 0 && (record_size > max_size || max_size % record_size != 0)) || !pipe_buffer_create_with_capacity(&f->buffer, max_size) || !pipe_buffer_reserve(&f->buffer)) {
        pipe_buffer_destroy(&f->buffer);
        heap_module_free(f);
        return NULL;
    }
    f->rewrite_on_overflow = mode.handle.rewrite_on_overflow;
    f->clear_on_overflow = mode.handle.clear_on_overflow;
    f->record_size = record_size;
    return (file*)f;
}
static bool pipefs_file_close(filesystem *base, file *bf) {
    pipefs_file *f = (pipefs_file*)bf;
    pipe_buffer_destroy(&f->buffer);
    heap_module_free(f);
    return true;
}

static uint64_t pipefs_file_size(filesystem *base, file *bf) {
    const pipefs_file *f = (const pipefs_file*)bf;
    return pipe_buffer_count(&f->buffer);
}
static uint64_t pipefs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    pipefs_file *f = (pipefs_file*)bf;
    if (f->record_size != 0 && size % f->record_size != 0) {
        return 0;
    }
    return pipe_buffer_read(&f->buffer, size, buffer);
}
static int64_t pipefs_file_write(filesystem *base, file *bf, const uint64_t size, const void *buffer) {
    pipefs_file *f = (pipefs_file*)bf;
    if (buffer == NULL && size != 0) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    if (f->record_size != 0 && size % f->record_size != 0) {
        return -1;
    }
    if (!pipe_buffer_reserve(&f->buffer)) {
        return -1;
    }

    if (f->clear_on_overflow) {
        const uint64_t available = pipe_buffer_capacity(&f->buffer) - pipe_buffer_count(&f->buffer);
        if (size > available) {
            pipe_buffer_clear(&f->buffer);
            return 0;
        }
    }
    if (!f->rewrite_on_overflow) {
        return (int64_t)pipe_buffer_write(&f->buffer, size, buffer);
    }

    const uint64_t capacity = pipe_buffer_capacity(&f->buffer);
    if (size >= capacity) {
        pipe_buffer_clear(&f->buffer);
        pipe_buffer_write(&f->buffer, capacity, (const char*)buffer + size - capacity);
        return (int64_t)size;
    }

    const uint64_t available = capacity - pipe_buffer_count(&f->buffer);
    const uint64_t discard = size > available ? size - available : 0;
    pipe_buffer_discard_front(&f->buffer, discard);
    pipe_buffer_write(&f->buffer, size, buffer);
    return (int64_t)size;
}


const filesystem_vtable pipefs_vtable = {
    .name = "pipefs",
    .size = sizeof(pipefs),
    .file_open = pipefs_file_open,
    .file_close = pipefs_file_close,
    .file_size = pipefs_file_size,
    .file_read = pipefs_file_read,
    .file_write = pipefs_file_write
};
