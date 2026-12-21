#include "shared/elf/elf.h"

#include "shared/memory.h"
#include "shared/string.h"


#define EI_CLASS 4
#define EI_DATA 5
#define EI_VERSION 6
#define ELFCLASS64 2
#define ELFDATA2LSB 1
#define EV_CURRENT 1
#define ET_DYN 3
#define EM_AMD64 62

#define PT_LOAD 1
#define PT_DYNAMIC 2
#define PT_INTERP 3
#define PT_TLS 7
#define PF_X 1

#define DT_NULL 0
#define DT_NEEDED 1
#define DT_PLTRELSZ 2
#define DT_RELA 7
#define DT_RELASZ 8
#define DT_RELAENT 9
#define DT_INIT 12
#define DT_FINI 13
#define DT_RELSZ 18

#define R_X86_64_NONE 0
#define R_X86_64_RELATIVE 8
#define ELF64_R_SYM(info) ((info) >> 32)
#define ELF64_R_TYPE(info) ((info) & 0xFFFFFFFF)


struct elf64_header {
    unsigned char e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
};

struct elf64_program_header {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
};

struct elf64_dynamic {
    int64_t d_tag;
    union {
        uint64_t d_ptr;
        uint64_t d_val;
    } d_un;
};

struct elf64_rela {
    uint64_t r_offset;
    uint64_t r_info;
    int64_t r_addend;
};

_Static_assert(sizeof(struct elf64_header) == 64, "Invalid ELF64 header layout");
_Static_assert(sizeof(struct elf64_program_header) == 56, "Invalid ELF64 program header layout");
_Static_assert(sizeof(struct elf64_dynamic) == 16, "Invalid ELF64 dynamic entry layout");
_Static_assert(sizeof(struct elf64_rela) == 24, "Invalid ELF64 relocation layout");


static bool elf_image_file_range(const struct elf_image *image, const uint64_t offset, const uint64_t size) {
    return offset <= image->size && size <= image->size - offset;
}

static struct elf64_program_header elf_image_program_header(const struct elf_image *image, const uint64_t index) {
    struct elf64_program_header header;
    const uint64_t offset = image->program_headers_offset + index * image->program_header_size;
    memcpy(&header, image->data + offset, sizeof(header));
    return header;
}

static enum elf_status elf_image_measure(struct elf_image *image, const uint64_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return elf_status_invalid_image;
    }

    const uint64_t alignment_mask = alignment - 1;
    bool found_load = false;
    bool valid_entry = false;
    image->min_vaddr = (uint64_t)-1;
    image->max_vaddr = 0;

    for (uint64_t i = 0; i < image->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(image, i);

        if (header.p_type == PT_INTERP || header.p_type == PT_TLS) {
            return elf_status_unsupported_image;
        }
        if (header.p_type != PT_LOAD) {
            continue;
        }
        if (header.p_filesz > header.p_memsz ||
            !elf_image_file_range(image, header.p_offset, header.p_filesz)) {
            return elf_status_invalid_image;
        }
        if (header.p_align > alignment) {
            return elf_status_unsupported_image;
        }
        if (header.p_align > 1) {
            if ((header.p_align & (header.p_align - 1)) != 0 ||
                (header.p_vaddr & (header.p_align - 1)) != (header.p_offset & (header.p_align - 1))) {
                return elf_status_invalid_image;
            }
        }
        if (header.p_memsz == 0) {
            continue;
        }
        if (header.p_vaddr > (uint64_t)-1 - header.p_memsz) {
            return elf_status_invalid_image;
        }

        const uint64_t segment_end = header.p_vaddr + header.p_memsz;
        if (segment_end > (uint64_t)-1 - alignment_mask) {
            return elf_status_invalid_image;
        }

        const uint64_t segment_begin_aligned = header.p_vaddr & ~alignment_mask;
        const uint64_t segment_end_aligned = (segment_end + alignment_mask) & ~alignment_mask;
        if (segment_begin_aligned < image->min_vaddr) {
            image->min_vaddr = segment_begin_aligned;
        }
        if (segment_end_aligned > image->max_vaddr) {
            image->max_vaddr = segment_end_aligned;
        }
        found_load = true;

        if ((header.p_flags & PF_X) != 0 &&
            image->entry >= header.p_vaddr &&
            image->entry < segment_end) {
            valid_entry = true;
        }
    }

    if (!found_load || !valid_entry) {
        return elf_status_invalid_image;
    }
    return elf_status_ok;
}

static void elf_image_copy_segments(const struct elf_image *image) {
    memset(image->memory, 0, image->max_vaddr - image->min_vaddr);

    for (uint64_t i = 0; i < image->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(image, i);
        if (header.p_type != PT_LOAD || header.p_filesz == 0) {
            continue;
        }

        memcpy(
            image->memory + (header.p_vaddr - image->min_vaddr),
            image->data + header.p_offset,
            header.p_filesz
        );
    }
}

static bool elf_image_memory_range(const struct elf_image *image, const uint64_t vaddr, const uint64_t size) {
    if (vaddr < image->min_vaddr) {
        return false;
    }

    const uint64_t offset = vaddr - image->min_vaddr;
    const uint64_t memory_size = image->max_vaddr - image->min_vaddr;
    return offset <= memory_size && size <= memory_size - offset;
}

static bool elf_image_file_offset(const struct elf_image *image, const uint64_t vaddr, const uint64_t size, uint64_t *file_offset) {
    for (uint64_t i = 0; i < image->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(image, i);
        if (header.p_type != PT_LOAD || vaddr < header.p_vaddr) {
            continue;
        }

        const uint64_t segment_offset = vaddr - header.p_vaddr;
        if (segment_offset <= header.p_filesz && size <= header.p_filesz - segment_offset) {
            *file_offset = header.p_offset + segment_offset;
            return elf_image_file_range(image, *file_offset, size);
        }
    }
    return false;
}

static enum elf_status elf_image_apply_relocations(const struct elf_image *image) {
    bool found_dynamic = false;
    bool found_rela = false;
    uint64_t rela_vaddr = 0;
    uint64_t rela_size = 0;

    for (uint64_t i = 0; i < image->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(image, i);
        if (header.p_type != PT_DYNAMIC) {
            continue;
        }
        if (found_dynamic || header.p_filesz % sizeof(struct elf64_dynamic) != 0 ||
            !elf_image_file_range(image, header.p_offset, header.p_filesz)) {
            return elf_status_invalid_image;
        }
        found_dynamic = true;

        bool found_end = false;
        const uint64_t entries_num = header.p_filesz / sizeof(struct elf64_dynamic);
        for (uint64_t j = 0; j < entries_num; j++) {
            struct elf64_dynamic dynamic;
            memcpy(&dynamic, image->data + header.p_offset + j * sizeof(dynamic), sizeof(dynamic));

            switch (dynamic.d_tag) {
                case DT_NULL:
                    found_end = true;
                    break;
                case DT_NEEDED:
                case DT_INIT:
                case DT_FINI:
                    return elf_status_unsupported_image;
                case DT_RELA:
                    rela_vaddr = dynamic.d_un.d_ptr;
                    found_rela = true;
                    break;
                case DT_RELASZ:
                    rela_size = dynamic.d_un.d_val;
                    break;
                case DT_RELAENT:
                    if (dynamic.d_un.d_val != sizeof(struct elf64_rela)) {
                        return elf_status_unsupported_image;
                    }
                    break;
                case DT_PLTRELSZ:
                case DT_RELSZ:
                    if (dynamic.d_un.d_val != 0) {
                        return elf_status_unsupported_image;
                    }
                    break;
                default:
                    break;
            }
            if (found_end) {
                break;
            }
        }
        if (!found_end) {
            return elf_status_invalid_image;
        }
    }

    if (!found_dynamic || rela_size == 0) {
        return elf_status_ok;
    }
    if (!found_rela || rela_size % sizeof(struct elf64_rela) != 0 ||
        !elf_image_memory_range(image, rela_vaddr, rela_size)) {
        return elf_status_invalid_image;
    }

    uint64_t rela_file_offset;
    if (!elf_image_file_offset(image, rela_vaddr, rela_size, &rela_file_offset)) {
        return elf_status_invalid_image;
    }

    const uint64_t load_bias = (uint64_t)image->memory - image->min_vaddr;
    const uint64_t rela_count = rela_size / sizeof(struct elf64_rela);
    for (uint64_t i = 0; i < rela_count; i++) {
        struct elf64_rela rela;
        memcpy(&rela, image->data + rela_file_offset + i * sizeof(rela), sizeof(rela));

        const uint64_t type = ELF64_R_TYPE(rela.r_info);
        if (type == R_X86_64_NONE) {
            continue;
        }
        if (type != R_X86_64_RELATIVE || ELF64_R_SYM(rela.r_info) != 0) {
            return elf_status_unsupported_image;
        }
        if (!elf_image_memory_range(image, rela.r_offset, sizeof(uint64_t))) {
            return elf_status_invalid_image;
        }

        const uint64_t value = load_bias + (uint64_t)rela.r_addend;
        memcpy(image->memory + (rela.r_offset - image->min_vaddr), &value, sizeof(value));
    }

    return elf_status_ok;
}


static enum elf_status elf_image_parse(struct elf_image *image, const void *data, const uint64_t size, const uint64_t alignment) {
    if (image == NULL) {
        return elf_status_invalid_image;
    }
    *image = (struct elf_image){
        .data = data,
        .size = size
    };

    if (data == NULL || size < sizeof(struct elf64_header)) {
        return elf_status_new_file_error;
    }

    struct elf64_header header;
    memcpy(&header, data, sizeof(header));
    static const uint8_t magic[] = {0x7f, 'E', 'L', 'F'};
    if (memcmp(header.e_ident, magic, sizeof(magic)) != 0 ||
        header.e_ident[EI_CLASS] != ELFCLASS64 ||
        header.e_ident[EI_DATA] != ELFDATA2LSB ||
        header.e_ident[EI_VERSION] != EV_CURRENT ||
        header.e_version != EV_CURRENT) {
        return elf_status_new_file_error;
    }
    if (header.e_type != ET_DYN || header.e_machine != EM_AMD64) {
        return elf_status_unsupported_image;
    }
    if (header.e_ehsize != sizeof(struct elf64_header) ||
        header.e_phentsize != sizeof(struct elf64_program_header) ||
        header.e_phnum == 0) {
        return elf_status_invalid_image;
    }

    const uint64_t headers_size = (uint64_t)header.e_phnum * header.e_phentsize;
    if (!elf_image_file_range(image, header.e_phoff, headers_size)) {
        return elf_status_invalid_image;
    }

    image->entry = header.e_entry;
    image->program_headers_offset = header.e_phoff;
    image->program_headers_num = header.e_phnum;
    image->program_header_size = header.e_phentsize;
    return elf_image_measure(image, alignment);
}


enum elf_status elf_image_create(struct elf_image *image, const void *data, const uint64_t size, const uint64_t alignment, const struct elf_allocator allocator) {
    enum elf_status status = elf_image_parse(image, data, size, alignment);
    if (status != elf_status_ok) {
        return status;
    }
    if (allocator.allocate == NULL || allocator.free == NULL) {
        return elf_status_memory_error;
    }

    image->allocator = allocator;
    const uint64_t memory_size = image->max_vaddr - image->min_vaddr;
    image->memory = image->allocator.allocate(memory_size);
    if (image->memory == NULL) {
        return elf_status_memory_error;
    }

    elf_image_copy_segments(image);
    status = elf_image_apply_relocations(image);
    if (status != elf_status_ok) {
        image->allocator.free(image->memory, memory_size);
        image->memory = NULL;
        return status;
    }
    return elf_status_ok;
}

void elf_image_run(const struct elf_image *image, const void *args) {
    typedef void (*elf_entry)(const void *args) __attribute__((sysv_abi));
    const elf_entry entry = (elf_entry)(image->memory + (image->entry - image->min_vaddr));
    entry(args);
}

bool elf_image_destroy(struct elf_image *image) {
    if (image == NULL || image->memory == NULL || image->allocator.free == NULL) {
        return false;
    }

    const uint64_t memory_size = image->max_vaddr - image->min_vaddr;
    if (!image->allocator.free(image->memory, memory_size)) {
        return false;
    }
    *image = (struct elf_image){0};
    return true;
}
