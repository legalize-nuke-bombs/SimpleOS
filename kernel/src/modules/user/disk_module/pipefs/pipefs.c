//
// Created by nikita on 25.12.2026.
//

#include "pipefs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/tqueue/stqueue.h>


#define PIPE_FILE_SIZE (4 * 1024)
STQUEUE_DEFINE(pipe_buffer, char, PIPE_FILE_SIZE);


typedef struct {
    pipe_buffer buffer;
} pipefs_file;

typedef struct {
    filesystem base;
} pipefs;


static file* pipefs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode != (FILE_MODE_READ | FILE_MODE_WRITE)) {
        return NULL;
    }
    pipefs_file *f = CALLOC(1 * sizeof(pipefs_file));
    if (f == NULL) {
        return NULL;
    }
    pipe_buffer_create(&f->buffer);
    return (file*)f;
}
static bool pipefs_file_close(filesystem *base, file *bf) {
    pipefs_file *f = (pipefs_file*)bf;
    pipe_buffer_destroy(&f->buffer);
    FREE(f);
    return true;
}

static uint64_t pipefs_file_size(filesystem *base, file *bf) {
    const pipefs_file *f = (pipefs_file*)bf;
    return pipe_buffer_count(&f->buffer);;
}

static uint64_t pipefs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    char* cbuffer = buffer;
    pipefs_file *f = (pipefs_file*)bf;
    for (uint64_t i = 0; i < size; i++) {
        char *cptr = pipe_buffer_front(&f->buffer);
        if (cptr == NULL) {
            return i;
        }
        const char c = *cptr;
        pipe_buffer_pop_front(&f->buffer);
        cbuffer[i] = c;
    }
    return size;
}


const filesystem_vtable pipefs_vtable = {
    .name = "pipefs",
    .size = sizeof(pipefs),
    .file_open = pipefs_file_open,
    .file_close = pipefs_file_close,
    .file_size = pipefs_file_size,
    .file_read = pipefs_file_read
};
