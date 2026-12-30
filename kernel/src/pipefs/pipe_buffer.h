#pragma once

#include <shared/types.h>


typedef struct pipe_buffer {
    uint8_t *data;
    uint64_t capacity;
    uint64_t head;
    uint64_t count;
} pipe_buffer;


bool pipe_buffer_create(pipe_buffer *this, uint64_t capacity);
void pipe_buffer_destroy(pipe_buffer *this);

uint64_t pipe_buffer_count(const pipe_buffer *this);
bool pipe_buffer_empty(const pipe_buffer *this);
bool pipe_buffer_full(const pipe_buffer *this);
uint64_t pipe_buffer_read(pipe_buffer *this, uint64_t size, void *output);
uint64_t pipe_buffer_write(pipe_buffer *this, uint64_t size, const void *input);
