#include "pipe_buffer.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/memory.h>
#include <shared/limits.h>


bool pipe_buffer_create(pipe_buffer *this, const uint64_t capacity) {
    if (this == NULL || capacity == 0 || capacity > INT64_MAX) {
        return false;
    }
    *this = (pipe_buffer){0};
    this->data = heap_module_allocate(capacity);
    if (this->data == NULL) {
        return false;
    }
    this->capacity = capacity;
    return true;
}
void pipe_buffer_destroy(pipe_buffer *this) {
    if (this == NULL) {
        return;
    }
    if (this->data) {
        heap_module_free(this->data);
    }
    *this = (pipe_buffer){0};
}


uint64_t pipe_buffer_count(const pipe_buffer *this) {
    return this->count;
}
bool pipe_buffer_empty(const pipe_buffer *this) {
    return this->count == 0;
}
bool pipe_buffer_full(const pipe_buffer *this) {
    return this->count == this->capacity;
}
uint64_t pipe_buffer_read(pipe_buffer *this, const uint64_t size, void *output) {
    if (this == NULL || (output == NULL && size)) {
        return 0;
    }
    const uint64_t result = size < this->count ? size : this->count;
    if (result == 0) {
        return 0;
    }

    const uint64_t first = result < this->capacity - this->head ? result : this->capacity - this->head;
    memcpy(output, this->data + this->head, first);
    if (first < result) {
        memcpy((uint8_t*)output + first, this->data, result - first);
    }
    this->head += result;
    if (this->head >= this->capacity) {
        this->head -= this->capacity;
    }
    this->count -= result;
    if (this->count == 0) {
        this->head = 0;
    }
    return result;
}
uint64_t pipe_buffer_write(pipe_buffer *this, const uint64_t size, const void *input) {
    if (this == NULL || size == 0 || input == NULL || pipe_buffer_full(this)) {
        return 0;
    }
    const uint64_t available = this->capacity - this->count;
    const uint64_t result = size < available ? size : available;
    uint64_t tail = this->head + this->count;
    if (tail >= this->capacity) {
        tail -= this->capacity;
    }

    const uint64_t first = result < this->capacity - tail ? result : this->capacity - tail;
    memcpy(this->data + tail, input, first);
    if (first < result) {
        memcpy(this->data, (const uint8_t*)input + first, result - first);
    }
    this->count += result;
    return result;
}
