//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_ELF_STATUS_H
#define SIMPLEOS_ELF_STATUS_H

enum elf_status {
    elf_status_ok,
    elf_status_new_file_error,
    elf_status_unsupported_image,
    elf_status_invalid_image,
    elf_status_memory_error,
};

#endif //SIMPLEOS_ELF_STATUS_H
