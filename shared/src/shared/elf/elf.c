#include "elf.h"

#include "../memory.h"


#define EI_NIDENT 16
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
#define DT_RELRSZ 35
#define DT_RELR 36
#define DT_RELRENT 37
#define DT_ANDROID_REL 0x6000000F
#define DT_ANDROID_RELSZ 0x60000010
#define DT_ANDROID_RELA 0x60000011
#define DT_ANDROID_RELASZ 0x60000012

#define R_X86_64_NONE 0
#define R_X86_64_RELATIVE 8
#define ELF64_R_SYM(info) ((info) >> 32)
#define ELF64_R_TYPE(info) ((info) & 0xFFFFFFFF)


struct elf64_header {
    uint8_t e_ident[EI_NIDENT];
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

struct elf_parse_view {
    const uint8_t *data;
    uint64_t size;
    uint64_t entry;
    uint64_t program_headers_offset;
    uint64_t program_headers_num;
    uint64_t min_vaddr;
    uint64_t max_vaddr;
};

_Static_assert(sizeof(struct elf64_header) == 64, "Invalid ELF64 header layout");
_Static_assert(sizeof(struct elf64_program_header) == 56, "Invalid ELF64 program header layout");
_Static_assert(sizeof(struct elf64_dynamic) == 16, "Invalid ELF64 dynamic entry layout");
_Static_assert(sizeof(struct elf64_rela) == 24, "Invalid ELF64 relocation layout");


static enum elf_status elf_image_parse(struct elf_parse_view *view, const void *data, uint64_t size, uint64_t alignment);
static enum elf_status elf_image_measure(struct elf_parse_view *view, uint64_t alignment);
static struct elf64_program_header elf_image_program_header(const struct elf_parse_view *view, uint64_t index);
static bool elf_image_file_range(const struct elf_parse_view *view, uint64_t offset, uint64_t size);
static bool elf_image_memory_range(const struct elf_parse_view *view, uint64_t vaddr, uint64_t size);
static void elf_image_copy_segments(const struct elf_parse_view *view, struct elf_image *image);
static enum elf_status elf_image_apply_relocations(const struct elf_parse_view *view, struct elf_image *image);


enum elf_status elf_image_create(struct elf_image *image, const void *data, const uint64_t size, const uint64_t alignment, const struct elf_allocator allocator) {
    if (image == nullptr) {
        return elf_status_invalid_argument;
    }
    *image = (struct elf_image){0};
    if (allocator.allocate == nullptr || allocator.free == nullptr) {
        return elf_status_invalid_argument;
    }
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return elf_status_invalid_argument;
    }

    struct elf_parse_view view;
    enum elf_status status = elf_image_parse(&view, data, size, alignment);
    if (status != elf_status_ok) {
        return status;
    }

    const uint64_t memory_size = view.max_vaddr - view.min_vaddr;
    if (memory_size > UINT64_MAX - (alignment - 1)) {
        return elf_status_invalid_image;
    }
    const uint64_t allocation_size = memory_size + alignment - 1;
    void *allocation = allocator.allocate(allocation_size);
    if (allocation == nullptr) {
        return elf_status_memory_error;
    }

    const uint64_t allocation_address = (uint64_t)allocation;
    const uint64_t remainder = allocation_address % alignment;
    const uint64_t padding = remainder == 0 ? 0 : alignment - remainder;
    if (allocation_address > UINT64_MAX - padding) {
        allocator.free(allocation, allocation_size);
        return elf_status_invalid_image;
    }

    image->memory = (uint8_t*)(allocation_address + padding);
    image->entry_offset = view.entry - view.min_vaddr;
    image->allocation = allocation;
    image->allocation_size = allocation_size;
    image->allocator = allocator;

    elf_image_copy_segments(&view, image);
    status = elf_image_apply_relocations(&view, image);
    if (status != elf_status_ok) {
        elf_image_destroy(image);
        return status;
    }
    return elf_status_ok;
}
void* elf_image_entry(const struct elf_image *image) {
    if (image == nullptr || image->memory == nullptr) {
        return nullptr;
    }
    return image->memory + image->entry_offset;
}
void elf_image_run(const struct elf_image *image, const void *args) {
    typedef void (*elf_entry)(const void *args) __attribute__((sysv_abi));
    const elf_entry entry = (elf_entry)elf_image_entry(image);
    if (entry == nullptr) {
        return;
    }
    entry(args);
}
void elf_image_move(struct elf_image *destination, struct elf_image *source) {
    if (destination == nullptr || source == nullptr || destination == source) {
        return;
    }
    *destination = *source;
    *source = (struct elf_image){0};
}
void elf_image_destroy(struct elf_image *image) {
    if (image == nullptr) {
        return;
    }
    if (image->allocation && image->allocator.free) {
        image->allocator.free(image->allocation, image->allocation_size);
    }
    *image = (struct elf_image){0};
}


static enum elf_status elf_image_parse(struct elf_parse_view *view, const void *data, const uint64_t size, const uint64_t alignment) {
    *view = (struct elf_parse_view){
        .data = data,
        .size = size
    };

    if (data == nullptr || size < sizeof(struct elf64_header)) {
        return elf_status_invalid_image;
    }

    struct elf64_header header;
    memcpy(&header, data, sizeof(header));
    static const uint8_t magic[] = {0x7F, 'E', 'L', 'F'};
    if (memcmp(header.e_ident, magic, sizeof(magic)) != 0 ||
        header.e_ident[EI_CLASS] != ELFCLASS64 ||
        header.e_ident[EI_DATA] != ELFDATA2LSB ||
        header.e_ident[EI_VERSION] != EV_CURRENT ||
        header.e_version != EV_CURRENT) {
        return elf_status_invalid_image;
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
    if (!elf_image_file_range(view, header.e_phoff, headers_size)) {
        return elf_status_invalid_image;
    }

    view->entry = header.e_entry;
    view->program_headers_offset = header.e_phoff;
    view->program_headers_num = header.e_phnum;
    return elf_image_measure(view, alignment);
}
static enum elf_status elf_image_measure(struct elf_parse_view *view, const uint64_t alignment) {
    const uint64_t alignment_mask = alignment - 1;
    bool found_load = false;
    bool valid_entry = false;
    view->min_vaddr = UINT64_MAX;
    view->max_vaddr = 0;

    for (uint64_t i = 0; i < view->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(view, i);

        if (header.p_type == PT_INTERP || header.p_type == PT_TLS) {
            return elf_status_unsupported_image;
        }
        if (header.p_type != PT_LOAD) {
            continue;
        }
        if (header.p_filesz > header.p_memsz ||
            !elf_image_file_range(view, header.p_offset, header.p_filesz)) {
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
        if (header.p_vaddr > UINT64_MAX - header.p_memsz) {
            return elf_status_invalid_image;
        }

        const uint64_t segment_end = header.p_vaddr + header.p_memsz;
        if (segment_end > UINT64_MAX - alignment_mask) {
            return elf_status_invalid_image;
        }

        const uint64_t segment_begin_aligned = header.p_vaddr & ~alignment_mask;
        const uint64_t segment_end_aligned = (segment_end + alignment_mask) & ~alignment_mask;
        if (segment_begin_aligned < view->min_vaddr) {
            view->min_vaddr = segment_begin_aligned;
        }
        if (segment_end_aligned > view->max_vaddr) {
            view->max_vaddr = segment_end_aligned;
        }
        found_load = true;

        const uint64_t segment_file_end = header.p_vaddr + header.p_filesz;
        if (header.p_flags & PF_X && view->entry >= header.p_vaddr && view->entry < segment_file_end) {
            valid_entry = true;
        }
    }

    if (!found_load || !valid_entry) {
        return elf_status_invalid_image;
    }
    return elf_status_ok;
}
static struct elf64_program_header elf_image_program_header(const struct elf_parse_view *view, const uint64_t index) {
    struct elf64_program_header header;
    const uint64_t offset = view->program_headers_offset + index * sizeof(struct elf64_program_header);
    memcpy(&header, view->data + offset, sizeof(header));
    return header;
}
static bool elf_image_file_range(const struct elf_parse_view *view, const uint64_t offset, const uint64_t size) {
    return offset <= view->size && size <= view->size - offset;
}
static bool elf_image_memory_range(const struct elf_parse_view *view, const uint64_t vaddr, const uint64_t size) {
    if (vaddr < view->min_vaddr) {
        return false;
    }

    const uint64_t offset = vaddr - view->min_vaddr;
    const uint64_t memory_size = view->max_vaddr - view->min_vaddr;
    return offset <= memory_size && size <= memory_size - offset;
}
static void elf_image_copy_segments(const struct elf_parse_view *view, struct elf_image *image) {
    memset(image->memory, 0, view->max_vaddr - view->min_vaddr);

    for (uint64_t i = 0; i < view->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(view, i);
        if (header.p_type != PT_LOAD || header.p_filesz == 0) {
            continue;
        }

        memcpy(
            image->memory + (header.p_vaddr - view->min_vaddr),
            view->data + header.p_offset,
            header.p_filesz
        );
    }
}
static enum elf_status elf_image_apply_relocations(const struct elf_parse_view *view, struct elf_image *image) {
    bool found_dynamic = false;
    bool found_rela = false;
    bool found_relasz = false;
    bool found_relaent = false;
    uint64_t rela_vaddr = 0;
    uint64_t rela_size = 0;

    for (uint64_t i = 0; i < view->program_headers_num; i++) {
        const struct elf64_program_header header = elf_image_program_header(view, i);
        if (header.p_type != PT_DYNAMIC) {
            continue;
        }
        if (found_dynamic || header.p_filesz % sizeof(struct elf64_dynamic) != 0 ||
            !elf_image_file_range(view, header.p_offset, header.p_filesz)) {
            return elf_status_invalid_image;
        }
        found_dynamic = true;

        bool found_end = false;
        const uint64_t entries_num = header.p_filesz / sizeof(struct elf64_dynamic);
        for (uint64_t j = 0; j < entries_num; j++) {
            struct elf64_dynamic dynamic;
            memcpy(&dynamic, view->data + header.p_offset + j * sizeof(dynamic), sizeof(dynamic));

            switch (dynamic.d_tag) {
                case DT_NULL:
                    found_end = true;
                    break;
                case DT_NEEDED:
                case DT_INIT:
                case DT_FINI:
                    return elf_status_unsupported_image;
                case DT_RELA:
                    if (found_rela) {
                        return elf_status_invalid_image;
                    }
                    rela_vaddr = dynamic.d_un.d_ptr;
                    found_rela = true;
                    break;
                case DT_RELASZ:
                    if (found_relasz) {
                        return elf_status_invalid_image;
                    }
                    rela_size = dynamic.d_un.d_val;
                    found_relasz = true;
                    break;
                case DT_RELAENT:
                    if (found_relaent) {
                        return elf_status_invalid_image;
                    }
                    found_relaent = true;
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
                case DT_RELRSZ:
                case DT_RELR:
                case DT_RELRENT:
                case DT_ANDROID_REL:
                case DT_ANDROID_RELSZ:
                case DT_ANDROID_RELA:
                case DT_ANDROID_RELASZ:
                    return elf_status_unsupported_image;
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

    if (!found_dynamic) {
        return elf_status_ok;
    }
    if (found_rela != found_relasz || (found_relaent && !found_rela)) {
        return elf_status_invalid_image;
    }
    if (!found_rela) {
        return elf_status_ok;
    }
    if (!found_relaent) {
        return elf_status_invalid_image;
    }
    if (rela_size == 0) {
        return elf_status_ok;
    }
    if (rela_size % sizeof(struct elf64_rela) != 0 || !elf_image_memory_range(view, rela_vaddr, rela_size)) {
        return elf_status_invalid_image;
    }

    const uint64_t load_bias = (uint64_t)image->memory - view->min_vaddr;
    const uint64_t rela_offset = rela_vaddr - view->min_vaddr;
    const uint64_t rela_count = rela_size / sizeof(struct elf64_rela);
    for (uint64_t i = 0; i < rela_count; i++) {
        struct elf64_rela rela;
        memcpy(&rela, image->memory + rela_offset + i * sizeof(rela), sizeof(rela));

        const uint64_t type = ELF64_R_TYPE(rela.r_info);
        if (type == R_X86_64_NONE) {
            continue;
        }
        if (type != R_X86_64_RELATIVE || ELF64_R_SYM(rela.r_info) != 0) {
            return elf_status_unsupported_image;
        }
        if (!elf_image_memory_range(view, rela.r_offset, sizeof(uint64_t))) {
            return elf_status_invalid_image;
        }

        const uint64_t value = load_bias + (uint64_t)rela.r_addend;
        memcpy(image->memory + (rela.r_offset - view->min_vaddr), &value, sizeof(value));
    }

    return elf_status_ok;
}
