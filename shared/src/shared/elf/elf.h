#pragma once

#include "../types.h"


enum elf_status {
    elf_status_ok,
    elf_status_invalid_argument,
    elf_status_unsupported_image,
    elf_status_invalid_image,
    elf_status_memory_error,
};

struct elf_allocator {
    void *(*allocate)(uint64_t size);
    void (*free)(void *memory, uint64_t size);
};

struct elf_image {
    uint8_t *memory;
    uint64_t entry_offset;
    void *allocation;
    uint64_t allocation_size;
    struct elf_allocator allocator;
};


// Static AMD64 PIE only. Create and move require an empty or destroyed destination.
enum elf_status elf_image_create(struct elf_image *image, const void *data, const uint64_t size, const uint64_t alignment, const struct elf_allocator allocator);
void* elf_image_entry(const struct elf_image *image);
void elf_image_run(const struct elf_image *image, const void *args);
void elf_image_move(struct elf_image *destination, struct elf_image *source);
void elf_image_destroy(struct elf_image *image);
