#ifndef LIBELF_ELF_H
#define LIBELF_ELF_H

#include "../types.h"


enum elf_status {
    elf_status_ok,
    elf_status_new_file_error,
    elf_status_unsupported_image,
    elf_status_invalid_image,
    elf_status_memory_error,
};

struct elf_allocator {
    void *(*allocate)(uint64_t size);
    bool (*free)(void *memory, uint64_t size);
};

struct elf_image {
    const uint8_t *data;
    uint64_t size;

    uint64_t entry;
    uint64_t program_headers_offset;
    uint64_t program_headers_num;
    uint64_t program_header_size;

    uint64_t min_vaddr;
    uint64_t max_vaddr;
    uint8_t *memory;
    struct elf_allocator allocator;
};


enum elf_status elf_image_create(struct elf_image *image, const void *data, uint64_t size, uint64_t alignment, struct elf_allocator allocator);
void elf_image_run(const struct elf_image *image, const void *args);
bool elf_image_destroy(struct elf_image *image);

#endif //LIBELF_ELF_H
