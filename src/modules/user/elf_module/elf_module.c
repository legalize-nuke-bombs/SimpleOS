//
// Created by nikita on 16.12.2026.
//

#include "elf_module.h"

#include "libelf/format/elf.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"
#include "../../core/logger_module/logger_module.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"


static void elf_module_on_create();
static void elf_module_on_destroy();
const struct user_module_vtable elf_module_vtable = {
    .base.name = "elf",
    .base.on_create = elf_module_on_create,
    .base.on_destroy = elf_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct elf_module {
    struct user_module base;
} elf_module;


static void elf_module_on_create() {

}
static void elf_module_on_destroy() {

}


struct elf_image {
    const uint8_t *data;
    uint64_t size;
    Elf64_Ehdr header;

    uint64_t min_vaddr;
    uint64_t max_vaddr;
    uint8_t *memory;
};

typedef void (*elf_entry_point_t)(void) __attribute__((sysv_abi));


static bool elf_module_file_range(const struct elf_image *image, const uint64_t offset, const uint64_t size) {
    return offset <= image->size && size <= image->size - offset;
}

static Elf64_Phdr elf_module_program_header(const struct elf_image *image, const uint64_t index) {
    Elf64_Phdr header;
    const uint64_t offset = image->header.e_phoff + index * image->header.e_phentsize;
    memcpy(&header, image->data + offset, sizeof(header));
    return header;
}

static enum elf_status elf_image_open(struct elf_image *image, const uint8_t *data, const uint64_t size) {
    *image = (struct elf_image){
        .data = data,
        .size = size
    };

    if (data == NULL || size < sizeof(Elf64_Ehdr)) {
        return elf_status_new_file_error;
    }

    memcpy(&image->header, data, sizeof(image->header));
    if (memcmp(image->header.e_ident, ELFMAG, SELFMAG) != 0 ||
        image->header.e_ident[EI_CLASS] != ELFCLASS64 ||
        image->header.e_ident[EI_DATA] != ELFDATA2LSB ||
        image->header.e_ident[EI_VERSION] != EV_CURRENT ||
        image->header.e_version != EV_CURRENT) {
        return elf_status_new_file_error;
    }
    if (image->header.e_type != ET_DYN || image->header.e_machine != EM_AMD64) {
        return elf_status_unsupported_image;
    }
    if (image->header.e_ehsize != sizeof(Elf64_Ehdr) ||
        image->header.e_phentsize != sizeof(Elf64_Phdr) ||
        image->header.e_phnum == 0) {
        return elf_status_invalid_image;
    }

    const uint64_t headers_size = (uint64_t)image->header.e_phnum * image->header.e_phentsize;
    if (!elf_module_file_range(image, image->header.e_phoff, headers_size)) {
        return elf_status_invalid_image;
    }

    return elf_status_ok;
}

static enum elf_status elf_module_measure_image(struct elf_image *image) {
    const uint64_t page_mask = (uint64_t)MPAGE_SIZE - 1;
    bool found_load = false;
    bool valid_entry = false;
    image->min_vaddr = (uint64_t)-1;
    image->max_vaddr = 0;

    for (uint64_t i = 0; i < image->header.e_phnum; i++) {
        const Elf64_Phdr header = elf_module_program_header(image, i);

        if (header.p_type == PT_INTERP || header.p_type == PT_TLS) {
            return elf_status_unsupported_image;
        }
        if (header.p_type != PT_LOAD) {
            continue;
        }
        if (header.p_filesz > header.p_memsz ||
            !elf_module_file_range(image, header.p_offset, header.p_filesz)) {
            return elf_status_invalid_image;
        }
        if (header.p_align > MPAGE_SIZE) {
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
        if (segment_end > (uint64_t)-1 - page_mask) {
            return elf_status_invalid_image;
        }

        const uint64_t segment_begin_page = header.p_vaddr & ~page_mask;
        const uint64_t segment_end_page = (segment_end + page_mask) & ~page_mask;
        if (segment_begin_page < image->min_vaddr) {
            image->min_vaddr = segment_begin_page;
        }
        if (segment_end_page > image->max_vaddr) {
            image->max_vaddr = segment_end_page;
        }
        found_load = true;

        if ((header.p_flags & PF_X) != 0 &&
            image->header.e_entry >= header.p_vaddr &&
            image->header.e_entry < segment_end) {
            valid_entry = true;
        }
    }

    if (!found_load || !valid_entry) {
        return elf_status_invalid_image;
    }
    return elf_status_ok;
}

static void elf_module_copy_segments(const struct elf_image *image) {
    memset(image->memory, 0, image->max_vaddr - image->min_vaddr);

    for (uint64_t i = 0; i < image->header.e_phnum; i++) {
        const Elf64_Phdr header = elf_module_program_header(image, i);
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

static bool elf_module_memory_range(const struct elf_image *image, const uint64_t vaddr, const uint64_t size) {
    if (vaddr < image->min_vaddr) {
        return false;
    }

    const uint64_t offset = vaddr - image->min_vaddr;
    const uint64_t memory_size = image->max_vaddr - image->min_vaddr;
    return offset <= memory_size && size <= memory_size - offset;
}

static bool elf_module_file_offset(const struct elf_image *image, const uint64_t vaddr, const uint64_t size, uint64_t *file_offset) {
    for (uint64_t i = 0; i < image->header.e_phnum; i++) {
        const Elf64_Phdr header = elf_module_program_header(image, i);
        if (header.p_type != PT_LOAD || vaddr < header.p_vaddr) {
            continue;
        }

        const uint64_t segment_offset = vaddr - header.p_vaddr;
        if (segment_offset <= header.p_filesz && size <= header.p_filesz - segment_offset) {
            *file_offset = header.p_offset + segment_offset;
            return elf_module_file_range(image, *file_offset, size);
        }
    }
    return false;
}

static enum elf_status elf_module_apply_relocations(const struct elf_image *image) {
    bool found_dynamic = false;
    bool found_rela = false;
    uint64_t rela_vaddr = 0;
    uint64_t rela_size = 0;

    for (uint64_t i = 0; i < image->header.e_phnum; i++) {
        const Elf64_Phdr header = elf_module_program_header(image, i);
        if (header.p_type != PT_DYNAMIC) {
            continue;
        }
        if (found_dynamic || header.p_filesz % sizeof(Elf64_Dyn) != 0 ||
            !elf_module_file_range(image, header.p_offset, header.p_filesz)) {
            return elf_status_invalid_image;
        }
        found_dynamic = true;

        bool found_end = false;
        const uint64_t entries_num = header.p_filesz / sizeof(Elf64_Dyn);
        for (uint64_t j = 0; j < entries_num; j++) {
            Elf64_Dyn dynamic;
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
                    if (dynamic.d_un.d_val != sizeof(Elf64_Rela)) {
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
    if (!found_rela || rela_size % sizeof(Elf64_Rela) != 0 ||
        !elf_module_memory_range(image, rela_vaddr, rela_size)) {
        return elf_status_invalid_image;
    }

    uint64_t rela_file_offset;
    if (!elf_module_file_offset(image, rela_vaddr, rela_size, &rela_file_offset)) {
        return elf_status_invalid_image;
    }

    const uint64_t load_bias = (uint64_t)image->memory - image->min_vaddr;
    const uint64_t rela_count = rela_size / sizeof(Elf64_Rela);
    for (uint64_t i = 0; i < rela_count; i++) {
        Elf64_Rela rela;
        memcpy(&rela, image->data + rela_file_offset + i * sizeof(rela), sizeof(rela));

        const uint64_t type = ELF64_R_TYPE(rela.r_info);
        if (type == R_X86_64_NONE) {
            continue;
        }
        if (type != R_X86_64_RELATIVE || ELF64_R_SYM(rela.r_info) != 0) {
            return elf_status_unsupported_image;
        }
        if (!elf_module_memory_range(image, rela.r_offset, sizeof(uint64_t))) {
            return elf_status_invalid_image;
        }

        const uint64_t value = load_bias + (uint64_t)rela.r_addend;
        memcpy(image->memory + (rela.r_offset - image->min_vaddr), &value, sizeof(value));
    }

    return elf_status_ok;
}


enum elf_status elf_module_execute(const uint8_t *script, const uint64_t script_size) {
    struct elf_image image;
    enum elf_status status = elf_image_open(&image, script, script_size);
    if (status != elf_status_ok) {
        return status;
    }

    status = elf_module_measure_image(&image);
    if (status != elf_status_ok) {
        return status;
    }

    const uint64_t memory_size = image.max_vaddr - image.min_vaddr;
    const uint64_t pages_num = memory_size / MPAGE_SIZE;
    image.memory = memory_module_reserve_pages(pages_num);
    if (image.memory == NULL) {
        return elf_status_memory_error;
    }

    elf_module_copy_segments(&image);
    status = elf_module_apply_relocations(&image);
    if (status != elf_status_ok) {
        memory_module_free_pages(image.memory, pages_num);
        return status;
    }

    const uint64_t entry_address = (uint64_t)image.memory + (image.header.e_entry - image.min_vaddr);
    const elf_entry_point_t entry_point = (elf_entry_point_t)entry_address;
    LOG(INFO, "Elf module executing image: base=%p entry=%p pages=%llu", image.memory, (void*)entry_address, pages_num);

    entry_point();

    if (!memory_module_free_pages(image.memory, pages_num)) {
        return elf_status_memory_error;
    }
    return elf_status_ok;
}
