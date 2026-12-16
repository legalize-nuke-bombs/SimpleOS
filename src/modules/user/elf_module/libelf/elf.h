#ifndef LIBELF_ELF_H
#define LIBELF_ELF_H

#include <stdint.h>


enum elf_status {
    elf_status_ok,
    elf_status_new_file_error,
    elf_status_unsupported_image,
    elf_status_invalid_image,
    elf_status_memory_error,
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
};


enum elf_status elf_image_open(struct elf_image *image, const void *data, uint64_t size, uint64_t alignment);
enum elf_status elf_image_load(struct elf_image *image, void *memory);

uint64_t elf_image_memory_size(const struct elf_image *image);
void* elf_image_entry_point(const struct elf_image *image);

#endif //LIBELF_ELF_H
